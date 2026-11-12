// The composition root for the running application (checkpoint N1).
//
// One object owns the wiring, both the Studio and (in its own main) the CLI ask it, and nothing in the Unreal layer
// constructs a planner, a provider, a model or a client. This root owns:
//
//   model runtime          LlamaCppProcess / LlamaCppClient, started lazily on the first request that needs it
//   knowledge sources      the shipped knowledge pack, chosen by the rule the CLI shares (nexa/knowledge/pack_location.hpp);
//                          NEXA_KNOWLEDGE_PACK overrides it, NEXA_KNOWLEDGE_FILE is the older one-document fallback
//   validator              the ten-dimension Validator, handed to the application
//   planner                SemanticPlanner: validated graph -> PhysicalSystemPlan with typed capability requirements
//   capability registry    CapabilityRegistry, filled from creation's standard providers - the ONLY place they are constructed
//   construction providers storey-envelope (experimental storeyed-building-envelope capability), primitive-concept
//   behaviour providers    motion-behaviours
//   world kernel           the authoritative world; the subsystem holds a pointer and projects it
//   projection adapter     an IWorldProjector the subsystem registers itself as
//
// Two ways a sentence is answered, and this object holds both:
//   templates   the hand-written Stool, exactly as before: fast, exact
//   knowledge   the local model, through NexaApplication, then the planning service and the registry
//
// Everything the model does happens on a caller-provided thread; nothing here touches Unreal objects.
#pragma once

#include <ctime>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

#include "NexaRenderModel.h"   // the texture sets a material word is drawn with (2026-11-05)
#include "nexa/foundation/log_paths.hpp"
#include "nexa/application/layout_learning.hpp"
#include "nexa/application/answer_cache.hpp"
#include "nexa/application/ask_decider.hpp"
#include "nexa/application/brief_reply.hpp"
#include "nexa/application/brief_programme.hpp"
#include "nexa/application/nexa_application.hpp"
#include "nexa/application/planning_service.hpp"
#include "nexa/application/construction_admission.hpp"
#include "nexa/creation/standard_providers.hpp"
#include "nexa/creation/templates/all.hpp"
#include "nexa/intent/compiler.hpp"
#include "nexa/intent/interpreter.hpp"
#include "nexa/knowledge/claim_store.hpp"
#include "nexa/knowledge/knowledge_source.hpp"
#include "nexa/knowledge/pack_location.hpp"
#include "nexa/knowledge/validator.hpp"
#include "nexa/planning/capability.hpp"
#include "nexa/planning/styles.hpp"
#include "nexa/revision/bill_of_materials.hpp"
#include "nexa/revision/cost_estimate.hpp"
#include "nexa/runtime/kernel.hpp"
#include "nexa/runtime/projector.hpp"

// The model adapter talks to Windows directly (CreateProcess, WinHTTP) and is engine-agnostic, so it includes
// <windows.h> itself. Inside Unreal that header's macros rename engine functions - GetEnvironmentVariable became
// GetEnvironmentVariableW in the game mode and would not compile. This is the boundary, so the engine's own guards
// go around it here and nowhere else.
#include "Windows/AllowWindowsPlatformTypes.h"
THIRD_PARTY_INCLUDES_START
#include "nexa/models/llama_cpp_client.hpp"
#include "nexa/models/llama_cpp_config.hpp"
#include "nexa/models/llama_cpp_process.hpp"
#include "nexa/models/model_identity.hpp"
THIRD_PARTY_INCLUDES_END
#include "Windows/HideWindowsPlatformTypes.h"
#ifdef GetEnvironmentVariable
#undef GetEnvironmentVariable
#endif

class FNexaComposition
{
public:
	/**
	 * Which knowledge pack this run uses: the same rule and the same path as the CLI (nexa/knowledge/pack_location.hpp).
	 * Until 2026-09-30 this class kept its own copy of the path, the 2026-09-26 restructure left it pointing at the old
	 * place, and every Studio run from then on answered unaided.
	 */
	static nexa::knowledge::PackChoice ChooseKnowledgePack(const std::string& ExecutableDir, const std::string& ProjectDir = {})
	{
		// ProjectDir first: it is the anchor that works in Studio. An editor run's executable lives in the ENGINE's
		// folder on another drive, so walking up from it never reaches this repository. The project folder is
		// frontend/studio, two levels below the repository root.
		std::error_code Ec;
		return nexa::knowledge::choosePack(std::getenv("NEXA_KNOWLEDGE_PACK"),
			{ std::filesystem::path(ProjectDir), std::filesystem::path(ExecutableDir), std::filesystem::current_path(Ec) });
	}
	explicit FNexaComposition(const std::string& ExecutableDir, const std::string& ProjectDir = {})
		: Config(nexa::models::LlamaCppConfig::resolve(ExecutableDir, ProjectDir))   // the project folder finds machine-learning/toolchain
		, Compiler(Interpreter)
	{
		// the registry: templates for the historical path, the shipped construction and behaviour providers for the
		// capability path. This constructor is the only place in the running application that constructs a provider.
		// the pre-N11 learning checkpoint L1: the layout model, when the machine has one (shadow unless NEXA_LAYOUT_MODEL says
		// use; off says off); the CLI makes the same choice, so both roots plan the same way
		{
			std::string Said;
			LayoutProposer = nexa::application::layout_learning::proposerFromEnvironment(ProjectDir.empty() ? std::filesystem::path(ExecutableDir) : std::filesystem::path(ProjectDir), Said);
			NEXA_LOG_INFO("Layout model : " + Said);
		}
		Registry = nexa::creation::standardRegistry(LayoutProposer);
		Registry->add(nexa::creation::standardTemplates());
		Planning = std::make_unique<nexa::application::WorldPlanningService>(std::make_shared<nexa::application::SemanticPlanner>(), Registry);
		// the size rules NEXA holds what it builds against (2026-10-22, plan step S4): the requirements pack the one rule
		// finds, the same choice as the CLI's
		{
			std::error_code Ec;
			const nexa::knowledge::PackChoice Rules = nexa::knowledge::chooseRequirementsPack(std::getenv("NEXA_REQUIREMENTS_PACK"),
				{ std::filesystem::path(ProjectDir), std::filesystem::path(ExecutableDir), std::filesystem::current_path(Ec) });
			std::unique_ptr<nexa::knowledge::LocalClaimStore> Store;
			if (!Rules.path.empty()) { Store = std::make_unique<nexa::knowledge::LocalClaimStore>(Rules.path); SizeRules = nexa::application::sizeRules(*Store); }
			NEXA_LOG_INFO("Requirements : " + nexa::knowledge::describeRequirementsChoice(Rules, Store.get(), SizeRules.size()));
			Planning->useSizeRules(SizeRules);
		}
		// G1 (2026-10-29): the words a brief is read with (the same rule as the CLI's) and what NEXA learned on this machine
		{
			std::error_code Ec;
			const nexa::knowledge::PackChoice VocabChoice = nexa::knowledge::chooseVocabularyPack(std::getenv("NEXA_VOCABULARY_PACK"),
				{ std::filesystem::path(ProjectDir), std::filesystem::path(ExecutableDir), std::filesystem::current_path(Ec) });
			VocabularyFolder = VocabChoice.path;   // the view reads the look of a building from the same folder (2026-11-04)
			if (!VocabChoice.path.empty()) BriefVocab = nexa::application::brief::Vocabulary::load(std::filesystem::path(VocabChoice.path) / nexa::knowledge::kBriefVocabularyFile);
			// where a thing can be built, India's official list and the places NEXA's documents are for (checkpoint E, 2026-10-30)
			if (!VocabChoice.path.empty()) BriefVocab.loadPlaces(std::filesystem::path(VocabChoice.path) / nexa::knowledge::kPlacesFile);
			// what published sources define a brief's words to mean, read before what the model learned (2026-10-30)
			if (!VocabChoice.path.empty()) BriefLearned.loadDefinitions(std::filesystem::path(VocabChoice.path) / nexa::knowledge::kBriefDefinitionsFile);
			// the finishes NEXA draws materials with, each with its source (2026-10-31); the table in templates.hpp is the fallback
			if (!VocabChoice.path.empty())
			{
				std::ifstream In(std::filesystem::path(VocabChoice.path) / nexa::knowledge::kFinishesFile);
				if (In) { try { const std::string Why = nexa::creation::loadFinishes(nexa::foundation::Json::parse(In)); if (!Why.empty()) NEXA_LOG_WARNING("Finishes : " + Why); } catch (const std::exception& E) { NEXA_LOG_WARNING(std::string("Finishes : not read - ") + E.what()); } }
			}
			// the architectural languages a thing can be built in, each number with its source (2026-11-05, the owner's references)
			if (!VocabChoice.path.empty())
			{
				std::ifstream InStyles(std::filesystem::path(VocabChoice.path) / nexa::knowledge::kStylesFile);
				if (InStyles) { try { const std::string Why = nexa::planning::loadStyles(nexa::foundation::Json::parse(InStyles)); if (!Why.empty()) NEXA_LOG_WARNING("Styles : " + Why); } catch (const std::exception& E) { NEXA_LOG_WARNING(std::string("Styles : not read - ") + E.what()); } }
			}
			// the texture sets the Studio draws a material word with, when the set is on this machine (2026-11-05, the owner's reference 3)
			if (!VocabChoice.path.empty())
			{
				const std::string TexFile = (std::filesystem::path(VocabChoice.path) / nexa::knowledge::kTexturesFile).string();
				const FString Why = NexaRender::LoadTextureCatalogue(UTF8_TO_TCHAR(TexFile.c_str()));
				if (!Why.IsEmpty()) NEXA_LOG_WARNING("Textures : " + std::string(TCHAR_TO_UTF8(*Why)));
				NEXA_LOG_INFO("Textures : " + std::to_string(NexaRender::TextureSetCount()) + " material words have a picture on this machine (" + TexFile + ")");
			}
			BriefLearned.load(nexa::application::brief::LearnedWords::defaultFile(ProjectDir.empty() ? std::filesystem::path(ExecutableDir) : std::filesystem::path(ProjectDir)));
			NEXA_LOG_INFO("Brief vocabulary : " + (BriefVocab.loaded() ? BriefVocab.file : std::string("not available")) + "; words defined by published sources: " + std::to_string(BriefLearned.defined.size())
				+ "; words learned on this machine: " + std::to_string(BriefLearned.words.size()) + " (" + BriefLearned.file.string() + ")");
			// the rates a design is priced with (2026-10-30, the owner's budget-aware design): an official, dated document
			// of a named place, read page by page; without it every estimate says it is not priced
			if (!VocabChoice.path.empty()) Rates = nexa::revision::RateBook::load(std::filesystem::path(VocabChoice.path) / nexa::knowledge::kPlinthAreaRatesFile);
			NEXA_LOG_INFO("Rates : " + (Rates.loaded() ? Rates.publisher + ", " + Rates.dated + " (" + Rates.place + "), " + std::to_string(Rates.tables.size()) + " kinds of building" : std::string("not available: nothing can be priced")));
			// the price book of a finished house's list (2026-11-08), in the same folder
			if (!VocabChoice.path.empty()) Prices = nexa::revision::PriceBook::load(std::filesystem::path(VocabChoice.path) / nexa::knowledge::kPriceBookFile);
			NEXA_LOG_INFO("Prices : " + (Prices.loaded() ? std::to_string(Prices.items.size()) + " items, collected " + Prices.collected_on : std::string("not available: the reply stays the account")));
		}
		// what a brief asks the design to hold - rooms by kind and how many, floors a word means - read with the same words
		// (2026-10-30; the CLI's same reader)
		Planning->useBriefReader(BriefReader());
		// The runtime's own log belongs with every other log under <repo>/logs. The project folder finds the repository;
		// the engine's executable folder (an editor run) does not, and once sent that log to E:\ (2026-09-27).
		if (!ProjectDir.empty()) Config.log_dir = nexa::foundation::logDir("model", ProjectDir);
		Client = std::make_shared<nexa::models::LlamaCppClient>(Config);
		// Evidence: every request and raw response of this run is written under <repo>/logs/runs/<stamp>/transcripts, so
		// what the model was actually asked and actually said can be read afterwards (one log folder, owner rule 2026-09-27).
		if (const std::string Runs = RunFolder(ExecutableDir, ProjectDir); !Runs.empty()) { TranscriptDir = Runs; Client->setTranscriptDir(Runs); }
		// the knowledge store (N4): a versioned pack (or directory of packs) the owner points NEXA_KNOWLEDGE_PACK at, else the
		// older one-document file at NEXA_KNOWLEDGE_FILE, else none. A configured store that cannot be read is kept as a
		// configured-but-unavailable source, so the understanding records an honest coverage failure instead of silence.
		const nexa::knowledge::PackChoice Choice = ChooseKnowledgePack(ExecutableDir, ProjectDir);
		const bool KnowledgeOff = Choice.basis == nexa::knowledge::PackChoice::Basis::SwitchedOff;
		std::shared_ptr<nexa::knowledge::KnowledgePackSource> PackSource;
		if (!Choice.path.empty()) PackSource = std::make_shared<nexa::knowledge::KnowledgePackSource>(Choice.path);
		std::shared_ptr<nexa::knowledge::IKnowledgeSource> Source = PackSource;
		if (!Source && !KnowledgeOff) if (const char* KnowledgeFile = std::getenv("NEXA_KNOWLEDGE_FILE")) if (*KnowledgeFile) Source = std::make_shared<nexa::knowledge::FileKnowledgeSource>(KnowledgeFile);
		Knowledge = Source;
		KnowledgePackPath = Choice.path;
		bKnowledgeSwitchedOff = KnowledgeOff;
		// the words the log shows, the same as the CLI's; the older one-document file has its own line
		KnowledgeLine = (!PackSource && Source)
			? (Source->available() ? "loaded the knowledge file " + Source->name() + " (named by NEXA_KNOWLEDGE_FILE)"
			                       : "not available " + Source->name() + " (named by NEXA_KNOWLEDGE_FILE)")
			: nexa::knowledge::describePackChoice(Choice, PackSource.get());
		nexa::application::ApplicationConfig AppConfig{};
		Validator = std::make_shared<const nexa::knowledge::Validator>(AppConfig.capabilities);
		// N10: the answer cache around the client. Every pass's answer is remembered by everything that can change it;
		// the runtime starts on the first miss, so a run whose answers are all remembered never loads the model.
		const nexa::models::ModelIdentity Id = Identity();
		Cached = std::make_shared<nexa::application::CachedModel>(Client,
			nexa::application::answerCacheConfig(ProjectDir.empty() ? std::filesystem::path(ExecutableDir) : std::filesystem::path(ProjectDir),
			                                     Id.weights_file + ":" + std::to_string(Id.weights_bytes), Source ? Source->name() : std::string("none"), TranscriptDir),
			[this](std::string& Error) { const nexa::models::ModelError Started = StartModel(); if (!Started.ok()) Error = Started.detail; return Started.ok(); });
		App = std::make_unique<nexa::application::NexaApplication>(Cached, AppConfig, Source, Validator);
		// ASK-NOT-GUESS 4b: the learned decider's parameters, when the machine has them (else the rule decides, said so in the log)
		if (!nexa::application::AskDecider::instance().load(nexa::application::AskDecider::defaultParameters(ProjectDir.empty() ? std::filesystem::path(ExecutableDir) : std::filesystem::path(ProjectDir))))
			NEXA_LOG_INFO("Ask decider : no learned parameters at " + nexa::application::AskDecider::defaultParameters(ProjectDir.empty() ? std::filesystem::path(ExecutableDir) : std::filesystem::path(ProjectDir)).string() + "; the rule decides");
	}
	/** N10: what the cache did in this process so far (for the log and the tests). */
	int AnswersFromCache() const { return Cached ? Cached->hits() : 0; }
	nexa::application::AnswerCacheStats CacheStats() const { return Cached ? Cached->stats() : nexa::application::AnswerCacheStats{}; }
	int ModelMemoryMB() const { return Runtime ? Runtime->memoryMB() : 0; }
	int AnswersFromModel() const { return Cached ? Cached->misses() : 0; }
	const nexa::application::AnswerCacheConfig& AnswerCache() const { return Cached->config(); }
	/** Tests only: another cache folder and identity (a recorded fixture), so the whole product path runs with no model. */
	void UseAnswerCacheForTests(const std::filesystem::path& Dir, const std::string& ModelIdentity, const std::string& KnowledgeSource, bool bAllowModel, double ReplayDelaySeconds = 0.0)
	{
		nexa::application::AnswerCacheConfig Cfg = Cached->config();
		Cfg.dir = Dir; Cfg.model_identity = ModelIdentity; Cfg.knowledge_source = KnowledgeSource; Cfg.enabled = true; Cfg.replay_delay_s = ReplayDelaySeconds;
		Cached = std::make_shared<nexa::application::CachedModel>(Client, Cfg,
			[this, bAllowModel](std::string& Error)
			{
				if (!bAllowModel) { Error = "This test allows no model: the answer was not in the recorded fixture."; return false; }
				const nexa::models::ModelError Started = StartModel(); if (!Started.ok()) Error = Started.detail; return Started.ok();
			});
		nexa::application::ApplicationConfig AppConfig{};
		App = std::make_unique<nexa::application::NexaApplication>(Cached, AppConfig, Knowledge, Validator);
	}
	/** Tests only: another layout proposer (or none), with the registry and the planning service built again around it. */
	void UseLayoutProposerForTests(std::shared_ptr<const nexa::planning::ILayoutProposer> Proposer)
	{
		LayoutProposer = std::move(Proposer);
		Registry = nexa::creation::standardRegistry(LayoutProposer);
		Registry->add(nexa::creation::standardTemplates());
		Planning = std::make_unique<nexa::application::WorldPlanningService>(std::make_shared<nexa::application::SemanticPlanner>(), Registry);
		Planning->useSizeRules(SizeRules);
		Planning->useBriefReader(BriefReader());
	}
	/** How this composition reads a brief into what the design holds (2026-10-30): the words it holds now, so a word the
	 *  Studio learns later in the run is read too. */
	std::function<nexa::knowledge::BriefRead(const std::string&)> BriefReader() const
	{
		return [this](const std::string& Sentence) { return nexa::application::brief::briefRead(Sentence, BriefVocab, BriefLearned); };
	}
	~FNexaComposition() { StopModel(); }
	FNexaComposition(const FNexaComposition&) = delete;
	FNexaComposition& operator=(const FNexaComposition&) = delete;

	// ---- the template path, unchanged in behaviour
	nexa::intent::CompileResult Compile(const std::string& Words) { return Compiler.compile(Words); }
	nexa::planning::PlanResult PlanWithTemplates(const nexa::intent::IntentDocument& Intent) const { return Registry->createPlan(Intent); }

	// ---- the capability path: a validated understanding -> the registry's choice -> a creation plan, with the explanation
	/** `Revision`: which build of this understanding this is; every entity's origin records it (N3). */
	nexa::application::PlanOutcome PlanWorld(const nexa::knowledge::ValidatedPhysicalGraph& Understanding, int Revision = 1) const { return Planning->plan(Understanding, Revision); }

	/**
	 * Plan, fill from qualified local knowledge/provider policy, then plan again. This is the same planning round
	 * used by the CLI. Model-backed relation completion belongs to NexaApplication::understand, not this method.
	 * `Understanding` is changed: added parts and relations carry their provenance.
	 */
	nexa::application::PlanOutcome PlanWorldCompleting(nexa::knowledge::ValidatedPhysicalGraph& Understanding, const std::string& Prompt, int Revision = 1) const
	{
		std::vector<nexa::knowledge::KnowledgeClaim> Candidates;
		if (Knowledge)
		{
			const std::string Head = nexa::application::anchorFor(Understanding.graph.source_prompt).head;
			Candidates = Knowledge->lookup(Head, Prompt.empty() ? Head : Prompt);
		}
		std::vector<std::string> Words; std::string Cur;
		for (unsigned char C : (Prompt.empty() ? Understanding.graph.source_prompt : Prompt))
		{
			if (std::isalnum(C)) Cur += static_cast<char>(std::tolower(C));
			else if (!Cur.empty()) { Words.push_back(Cur); Cur.clear(); }
		}
		if (!Cur.empty()) Words.push_back(Cur);
		nexa::application::CompletionReport Report;
		nexa::application::PlanOutcome Out = Planning->planWithCompletion(Understanding, Candidates, Words, Report, Revision);
		return Out;
	}

	/**
	 * A folder for this run's evidence, under the repository on D: - builds/runs/<yyyymmdd-HHMMSS>. Empty when the
	 * repository cannot be located, in which case nothing is recorded rather than written somewhere unexpected.
	 */
	static std::string RunFolder(const std::string& ExecutableDir, const std::string& ProjectDir)
	{
		// <repo>/logs/runs/<stamp>/transcripts. The project folder is the anchor: an editor run's executable is the
		// engine's own, on another drive, and finds no repository above it.
		const std::filesystem::path Hint = ProjectDir.empty() ? std::filesystem::path(ExecutableDir) : std::filesystem::path(ProjectDir);
		std::filesystem::path Dir = nexa::foundation::logDir("runs", Hint) / nexa::foundation::runStamp() / "transcripts";
		std::error_code Ec; std::filesystem::create_directories(Dir, Ec);
		if (Ec) return {};
		return Dir.string();
	}

	/** Where this run's raw model requests and responses are being written; empty when nothing is recorded. */
	const std::string& Transcripts() const { return TranscriptDir; }

	/** Which knowledge pack this run is using, for the screen and the log; empty when none was found. */
	const std::string& KnowledgePack() const { return KnowledgePackPath; }
	bool HasKnowledge() const { return static_cast<bool>(Knowledge); }
	/** True when a knowledge source loaded with at least one claim. */
	bool KnowledgeAvailable() const { return Knowledge && Knowledge->available(); }
	/** True when NEXA_KNOWLEDGE_PACK=none switched knowledge off on purpose. */
	bool KnowledgeSwitchedOff() const { return bKnowledgeSwitchedOff; }
	/** What this run's knowledge is, in the words the CLI also prints: "loaded <path> (...)", "none (...)", "not available <path> (...)". */
	const std::string& KnowledgeStatus() const { return KnowledgeLine; }
	const nexa::planning::ICapabilityRegistry& Capabilities() const { return *Registry; }
	/** G1: what a brief is read with, and the words NEXA learned on this machine. */
	const nexa::application::brief::Vocabulary& GetBriefVocabulary() const { return BriefVocab; }
	const nexa::application::brief::LearnedWords& GetBriefWords() const { return BriefLearned; }
	const nexa::revision::RateBook& GetRates() const { return Rates; }
	const nexa::revision::PriceBook& GetPrices() const { return Prices; }
	/** The vocabulary folder this run reads its data files from (the brief's words, the finishes, the look); empty when none was found. */
	const std::string& VocabularyPath() const { return VocabularyFolder; }

	// ---- the world kernel and its projector
	nexa::runtime::WorldKernel* Kernel() { return WorldKernel.get(); }
	const nexa::runtime::WorldKernel* Kernel() const { return WorldKernel.get(); }
	/** A fresh kernel around this world; the previous one is gone. Returns the new kernel for the caller to hold. */
	nexa::runtime::WorldKernel* ResetKernel(nexa::world::World World, unsigned Workers = 2)
	{
		WorldKernel = std::make_unique<nexa::runtime::WorldKernel>(std::move(World), Workers);
		if (Projector) Projector->clearProjection();
		return WorldKernel.get();
	}
	void DropKernel() { WorldKernel.reset(); if (Projector) Projector->clearProjection(); }
	void SetProjector(nexa::runtime::IWorldProjector* P) { Projector = P; }
	nexa::runtime::IWorldProjector* GetProjector() const { return Projector; }

	// ---- the knowledge path
	bool ModelConfigured() const
	{
		return std::filesystem::exists(Config.server_exe) && std::filesystem::exists(Config.model_gguf);
	}
	std::string ModelUnavailableReason() const
	{
		if (!std::filesystem::exists(Config.server_exe)) return "The local model runtime is not at " + Config.server_exe.string() + " (looked via " + Config.how_resolved + ").";
		if (!std::filesystem::exists(Config.model_gguf)) return "The model weights are not at " + Config.model_gguf.string() + ".";
		return {};
	}
	/** Idempotent. Slow the first time (the 7B takes 17-30 s to load here); instant afterwards. */
	nexa::models::ModelError StartModel()
	{
		if (Runtime && Runtime->running()) return nexa::models::ModelError::none();
		if (!Runtime) Runtime = std::make_unique<nexa::models::LlamaCppProcess>(Config);
		return Runtime->start();
	}
	void StopModel() { if (Runtime) Runtime->stop(); }
	bool ModelRunning() const { return Runtime && Runtime->running(); }
	/** The model client, for a short closed question (N8 step 5). One caller at a time: the subsystem never asks it while
	 *  an understanding is running, and never asks two closed questions at once. */
	nexa::intent::IStructuredTextModel& Model() { return *Cached; }   // N10: through the answer cache, like every pass
	const nexa::models::LlamaCppConfig& ModelConfig() const { return Config; }
	nexa::models::ModelIdentity Identity() const { return nexa::models::identify(Config.model_gguf, Config.server_exe); }

	/**
	 * Blocking: minutes on this machine. Call it from a worker thread and marshal the result back.
	 * `Cancel` is the request's stop switch. Cancelling it makes the worker return at the next pass boundary instead
	 * of running to the end for an answer nobody will read.
	 */
	nexa::application::UnderstandingResult Understand(const std::string& Prompt, const nexa::application::ProgressFn& Progress,
	                                                  nexa::foundation::CancellationTokenPtr Cancel = nullptr)
	{
		auto R = App->understand(Prompt, Progress, std::move(Cancel));
		R.model_identity = Identity().toJson();
		return R;
	}
	nexa::application::NexaApplication& Application() { return *App; }
	const nexa::knowledge::Validator& GetValidator() const { return *Validator; }

private:
	nexa::models::LlamaCppConfig Config;
	nexa::intent::Interpreter Interpreter;
	nexa::intent::IntentCompiler Compiler;
	std::shared_ptr<const nexa::planning::ILayoutProposer> LayoutProposer;   // L1: none unless a layout model is on the machine
	std::shared_ptr<nexa::planning::CapabilityRegistry> Registry;
	std::unique_ptr<nexa::application::WorldPlanningService> Planning;
	std::vector<nexa::knowledge::NormalizedClaim> SizeRules;   // the requirements pack's size rules (2026-10-22, plan step S4)
	nexa::application::brief::Vocabulary BriefVocab;          // G1: units, number words, grammar words, roles (data with sources)
	nexa::revision::RateBook Rates;                           // what a design is priced with: one official, dated document's rates (2026-10-30)
	nexa::revision::PriceBook Prices;                         // a finished house's price list: stores' offers, official norms, wages (2026-11-08)
	std::string VocabularyFolder;                             // see VocabularyPath()
	nexa::application::brief::LearnedWords BriefLearned;      // G1: what NEXA's model learned a brief's words mean, on this machine
	std::shared_ptr<const nexa::knowledge::Validator> Validator;
	std::unique_ptr<nexa::models::LlamaCppProcess> Runtime;
	std::shared_ptr<nexa::models::LlamaCppClient> Client;
	std::shared_ptr<nexa::application::CachedModel> Cached;   // N10: the client behind the answer cache
	std::shared_ptr<nexa::knowledge::IKnowledgeSource> Knowledge;
	std::string KnowledgePackPath;
	std::string KnowledgeLine;
	bool bKnowledgeSwitchedOff = false;
	std::string TranscriptDir;
	std::unique_ptr<nexa::application::NexaApplication> App;
	std::unique_ptr<nexa::runtime::WorldKernel> WorldKernel;
	nexa::runtime::IWorldProjector* Projector = nullptr;
};

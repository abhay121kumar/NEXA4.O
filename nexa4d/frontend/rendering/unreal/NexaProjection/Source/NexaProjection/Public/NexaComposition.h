// The composition root for the running application (checkpoint N1).
//
// One object owns the wiring, both the Studio and (in its own main) the CLI ask it, and nothing in the Unreal layer
// constructs a planner, a provider, a model or a client. This root owns:
//
//   model runtime          LlamaCppProcess / LlamaCppClient, started lazily on the first request that needs it
//   knowledge sources      a licensed local corpus when NEXA_KNOWLEDGE_FILE names one, else none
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
#include <memory>
#include <string>
#include <vector>

#include "nexa/foundation/log_paths.hpp"
#include "nexa/application/nexa_application.hpp"
#include "nexa/application/planning_service.hpp"
#include "nexa/application/construction_admission.hpp"
#include "nexa/creation/standard_providers.hpp"
#include "nexa/creation/templates/all.hpp"
#include "nexa/intent/compiler.hpp"
#include "nexa/intent/interpreter.hpp"
#include "nexa/knowledge/claim_store.hpp"
#include "nexa/knowledge/knowledge_source.hpp"
#include "nexa/knowledge/validator.hpp"
#include "nexa/planning/capability.hpp"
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
	 * The knowledge pack NEXA ships with. Looked for beside the running binary and above it, so Studio behaves exactly
	 * as the CLI does and no environment variable is needed. NEXA_KNOWLEDGE_PACK overrides it; NEXA_KNOWLEDGE_PACK=none
	 * turns knowledge off for a comparison run. Returns "" when there is none, and the caller then runs unaided.
	 */
	static std::string ShippedKnowledgePack(const std::string& ExecutableDir, const std::string& ProjectDir = {})
	{
		// ProjectDir is the anchor that actually works in Studio: an editor run's executable lives in the ENGINE's
		// folder on another drive, so walking up from it never reaches this repository. The project folder is
		// apps/studio, and the pack is two levels above it.
		const char* Relative = "assets/knowledge/dwelling-candidates-20260913";
		std::error_code Ec;
		for (std::filesystem::path Base : { std::filesystem::path(ProjectDir), std::filesystem::path(ExecutableDir), std::filesystem::current_path(Ec) })
		{
			if (Base.empty()) continue;
			std::filesystem::path P = Base;
			for (int Up = 0; Up < 8 && !P.empty(); ++Up)
			{
				const std::filesystem::path Candidate = P / Relative;
				if (std::filesystem::is_directory(Candidate, Ec)) return Candidate.string();
				if (!P.has_parent_path() || P.parent_path() == P) break;
				P = P.parent_path();
			}
		}
		return {};
	}
	explicit FNexaComposition(const std::string& ExecutableDir, const std::string& ProjectDir = {})
		: Config(nexa::models::LlamaCppConfig::resolve(ExecutableDir))
		, Compiler(Interpreter)
	{
		// the registry: templates for the historical path, the shipped construction and behaviour providers for the
		// capability path. This constructor is the only place in the running application that constructs a provider.
		Registry = nexa::creation::standardRegistry();
		Registry->add(nexa::creation::standardTemplates());
		Planning = std::make_unique<nexa::application::WorldPlanningService>(std::make_shared<nexa::application::SemanticPlanner>(), Registry);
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
		std::string PackPath;
		if (const char* Pack = std::getenv("NEXA_KNOWLEDGE_PACK")) PackPath = Pack;
		const bool KnowledgeOff = PackPath == "none";
		if (PackPath.empty() && !KnowledgeOff) PackPath = ShippedKnowledgePack(ExecutableDir, ProjectDir);
		std::shared_ptr<nexa::knowledge::IKnowledgeSource> Source;
		if (!KnowledgeOff && !PackPath.empty()) Source = std::make_shared<nexa::knowledge::KnowledgePackSource>(PackPath);
		if (!Source && !KnowledgeOff) if (const char* KnowledgeFile = std::getenv("NEXA_KNOWLEDGE_FILE")) if (*KnowledgeFile) Source = std::make_shared<nexa::knowledge::FileKnowledgeSource>(KnowledgeFile);
		Knowledge = Source;
		KnowledgePackPath = PackPath;
		nexa::application::ApplicationConfig AppConfig{};
		Validator = std::make_shared<const nexa::knowledge::Validator>(AppConfig.capabilities);
		App = std::make_unique<nexa::application::NexaApplication>(Client, AppConfig, Source, Validator);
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
	const nexa::planning::ICapabilityRegistry& Capabilities() const { return *Registry; }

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
	std::shared_ptr<nexa::planning::CapabilityRegistry> Registry;
	std::unique_ptr<nexa::application::WorldPlanningService> Planning;
	std::shared_ptr<const nexa::knowledge::Validator> Validator;
	std::unique_ptr<nexa::models::LlamaCppProcess> Runtime;
	std::shared_ptr<nexa::models::LlamaCppClient> Client;
	std::shared_ptr<nexa::knowledge::IKnowledgeSource> Knowledge;
	std::string KnowledgePackPath;
	std::string TranscriptDir;
	std::unique_ptr<nexa::application::NexaApplication> App;
	std::unique_ptr<nexa::runtime::WorldKernel> WorldKernel;
	nexa::runtime::IWorldProjector* Projector = nullptr;
};

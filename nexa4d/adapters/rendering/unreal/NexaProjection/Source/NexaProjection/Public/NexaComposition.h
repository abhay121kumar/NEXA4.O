// The composition root for the running application.
//
// Before this existed the Unreal subsystem built the interpreter, the template registry and the synthesiser itself,
// inside BeginCreation, and the command line built them again. Composition belonged to whichever application was
// running. Now one object owns the wiring, both applications ask it, and nothing in the Unreal layer constructs a
// planner, a model or a client.
//
// Two ways a sentence is answered, and this object holds both:
//
//   templates   the hand-written Stool, exactly as before: fast, exact, and the only thing NEXA can build geometry for
//   knowledge   the local model, through NexaApplication: what an unseen thing is made of, validated, not built
//
// The model runtime is started lazily, on the first request that needs it, and kept alive for the rest of the run.
// Everything the model does happens on a caller-provided thread; nothing here touches Unreal objects, so nothing
// here needs the game thread.
#pragma once

#include <memory>
#include <string>

#include "nexa/application/nexa_application.hpp"
#include "nexa/knowledge/knowledge_source.hpp"
#include "nexa/creation/templates/all.hpp"
#include "nexa/intent/compiler.hpp"
#include "nexa/intent/interpreter.hpp"
#include "nexa/planning/capability.hpp"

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
	explicit FNexaComposition(const std::string& ExecutableDir)
		: Config(nexa::models::LlamaCppConfig::resolve(ExecutableDir))
		, Compiler(Interpreter)
	{
		Registry.add(nexa::creation::standardTemplates());
		Client = std::make_shared<nexa::models::LlamaCppClient>(Config);
		// a licensed local corpus of physical claims, if the owner has pointed NEXA_KNOWLEDGE_FILE at one; never a template
		std::shared_ptr<nexa::knowledge::IKnowledgeSource> Source;
		if (const char* KnowledgeFile = std::getenv("NEXA_KNOWLEDGE_FILE")) if (*KnowledgeFile)
		{
			auto File = std::make_shared<nexa::knowledge::FileKnowledgeSource>(KnowledgeFile);
			if (File->loaded()) Source = File;
		}
		App = std::make_unique<nexa::application::NexaApplication>(Client, nexa::application::ApplicationConfig{}, Source);
	}
	~FNexaComposition() { StopModel(); }
	FNexaComposition(const FNexaComposition&) = delete;
	FNexaComposition& operator=(const FNexaComposition&) = delete;

	// ---- the template path, unchanged in behaviour
	nexa::intent::CompileResult Compile(const std::string& Words) { return Compiler.compile(Words); }
	nexa::planning::PlanResult PlanWithTemplates(const nexa::intent::IntentDocument& Intent) const { return Registry.createPlan(Intent); }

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

	/** Blocking: minutes on this machine. Call it from a worker thread and marshal the result back. */
	nexa::application::UnderstandingResult Understand(const std::string& Prompt, const nexa::application::ProgressFn& Progress)
	{
		auto R = App->understand(Prompt, Progress);
		R.model_identity = Identity().toJson();
		return R;
	}
	nexa::application::NexaApplication& Application() { return *App; }

private:
	nexa::models::LlamaCppConfig Config;
	nexa::intent::Interpreter Interpreter;
	nexa::intent::IntentCompiler Compiler;
	nexa::planning::CapabilityRegistry Registry;
	std::unique_ptr<nexa::models::LlamaCppProcess> Runtime;
	std::shared_ptr<nexa::models::LlamaCppClient> Client;
	std::unique_ptr<nexa::application::NexaApplication> App;
};

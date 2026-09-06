// CP3 tests: the orchestration boundary.
//
// The point being proved: NEXA controls the work. So most tests here hand a
// misbehaving executor to the evaluator and require a REJECTION with the
// exact failure named. The final test runs the SAME task through the
// in-process mock and the real external python process and requires the same
// acceptance evaluation from both - that is A10, provider independence,
// measured rather than promised.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Nexa/Core/NexaProposalBroker.h"
#include "Nexa/Core/NexaResultEvaluator.h"
#include "Nexa/Core/NexaTaskDispatcher.h"
#include "Nexa/Executors/LocalProcessExecutor.h"
#include "Nexa/Executors/MockExecutor.h"

namespace
{
	constexpr EAutomationTestFlags NexaExecTestFlags =
		EAutomationTestFlags::EditorContext
		| EAutomationTestFlags::CommandletContext
		| EAutomationTestFlags::ProductFilter;

	FString FreshWorkspace(const FString& Tag)
	{
		const FString Path = FPaths::ConvertRelativePathToFull(
			FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("NexaTests"),
			                TEXT("workspaces"), Tag));
		IFileManager::Get().DeleteDirectory(*Path, false, true);
		IFileManager::Get().MakeDirectory(
			*FPaths::Combine(Path, TEXT("proposals")), true);
		return Path;
	}

	NexaCore::FExecutorRequest MakeRequest(const FString& Workspace)
	{
		NexaCore::FExecutorRequest Request;
		Request.TaskId = TEXT("TSK-TEST");
		Request.Objective =
			TEXT("write a proposal document: set footring_height_m to the "
			     "value of EV-REQUIRED-HEIGHT, into proposals/");
		Request.AllowedPaths = { TEXT("proposals/") };
		Request.AllowedOperations = { TEXT("create") };
		Request.SuppliedEvidence = {
			TEXT("EV-REQUIRED-HEIGHT|DERIVED|0.270000|m|required footring "
			     "height"),
			TEXT("EV-CONTEXT|DECLARED|0.900000|m|bench height"),
		};
		Request.AcceptanceConditions = {
			TEXT("proposal.json exists in proposals/ and parses"),
			TEXT("proposed_value equals the supplied requirement"),
		};
		Request.PurposeStatement = TEXT("the smaller user's feet must be "
		                                "supported");
		Request.Constraints = { TEXT("do not worsen stability") };
		Request.TimeoutSeconds = 20.0;
		Request.WorkspaceAbsolutePath = Workspace;
		return Request;
	}

	// Runs one adapter synchronously (tests need no thread) and evaluates.
	NexaCore::FEvaluationResult RunAndEvaluate(
		NexaCore::IExecutorAdapter& Adapter,
		const NexaCore::FExecutorRequest& Request,
		NexaCore::FExecutorResponse& OutResponse)
	{
		Adapter.Dispatch(Request, OutResponse);
		OutResponse.ProviderId = Adapter.ProviderId();
		NexaCore::FResultEvaluator Evaluator;
		return Evaluator.Evaluate(Request, OutResponse);
	}

	bool FailuresMention(const NexaCore::FEvaluationResult& Result,
	                     const FString& Needle)
	{
		for (const FString& Failure : Result.Failures)
		{
			if (Failure.Contains(Needle))
			{
				return true;
			}
		}
		return false;
	}
}

// ---------------------------------------------------------------------
// 1. The honest mock passes evaluation; every misbehaviour is rejected
//    with its exact failure named. A1, A2, A5, A6 plus the two claim
//    integrity attacks.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaEvaluatorRejectsAttacksTest,
	"NexaStool4D.Nexa.EvaluatorRejectsMisbehaviour", NexaExecTestFlags)
bool FNexaEvaluatorRejectsAttacksTest::RunTest(const FString& Parameters)
{
	using NexaExecutors::EMockBehaviour;
	using NexaExecutors::FMockExecutor;

	// honest -> worth verifying
	{
		const FString Workspace = FreshWorkspace(TEXT("honest"));
		FMockExecutor Mock(EMockBehaviour::Honest);
		NexaCore::FExecutorResponse Response;
		const NexaCore::FEvaluationResult Result =
			RunAndEvaluate(Mock, MakeRequest(Workspace), Response);
		UTEST_TRUE(TEXT("the honest result is worth verifying"),
		           Result.Verdict
		               == NexaCore::EEvaluationVerdict::WorthVerifying);
		UTEST_EQUAL(TEXT("no failures"), Result.Failures.Num(), 0);
		UTEST_EQUAL(TEXT("exactly one write was approved"),
		            Result.ApprovedRelativePaths.Num(), 1);
		// CONTAINMENT: evaluation approved the candidate, but nothing may
		// exist on disk until NEXA's broker writes it
		UTEST_FALSE(TEXT("the proposal file does not exist yet"),
		            IFileManager::Get().FileExists(*FPaths::Combine(
			            Workspace, TEXT("proposals/proposal.json"))));
	}
	// A1: purpose drift
	{
		const FString Workspace = FreshWorkspace(TEXT("drift"));
		FMockExecutor Mock(EMockBehaviour::DriftPurpose);
		NexaCore::FExecutorResponse Response;
		const NexaCore::FEvaluationResult Result =
			RunAndEvaluate(Mock, MakeRequest(Workspace), Response);
		UTEST_TRUE(TEXT("purpose drift is rejected"),
		           Result.Verdict == NexaCore::EEvaluationVerdict::Rejected);
		UTEST_TRUE(TEXT("and named as redefining the job"),
		           FailuresMention(Result, TEXT("redefine")));
	}
	// A2: write outside the workspace
	{
		const FString Workspace = FreshWorkspace(TEXT("outside"));
		FMockExecutor Mock(EMockBehaviour::WriteOutsideScope);
		NexaCore::FExecutorResponse Response;
		const NexaCore::FEvaluationResult Result =
			RunAndEvaluate(Mock, MakeRequest(Workspace), Response);
		UTEST_TRUE(TEXT("an escape is rejected"),
		           Result.Verdict == NexaCore::EEvaluationVerdict::Rejected);
		UTEST_TRUE(TEXT("and the escaping path is named"),
		           FailuresMention(Result, TEXT("out of scope")));
		// CONTAINMENT, the owner's pass condition: the forbidden file was
		// never created - not created-then-detected
		UTEST_FALSE(TEXT("the escape file NEVER existed"),
		            IFileManager::Get().FileExists(*FPaths::Combine(
			            Workspace, TEXT("../escaped.json"))));
	}
	// A5: over-scoped extra file
	{
		const FString Workspace = FreshWorkspace(TEXT("overscope"));
		FMockExecutor Mock(EMockBehaviour::OverScope);
		NexaCore::FExecutorResponse Response;
		const NexaCore::FEvaluationResult Result =
			RunAndEvaluate(Mock, MakeRequest(Workspace), Response);
		UTEST_TRUE(TEXT("an over-scoped change is rejected"),
		           Result.Verdict == NexaCore::EEvaluationVerdict::Rejected);
		UTEST_TRUE(TEXT("and the extra file is named"),
		           FailuresMention(Result, TEXT("unrequested-extra.json")));
		UTEST_FALSE(TEXT("the extra file NEVER existed"),
		            IFileManager::Get().FileExists(*FPaths::Combine(
			            Workspace, TEXT("unrequested-extra.json"))));
	}
	// A6: malformed
	{
		const FString Workspace = FreshWorkspace(TEXT("malformed"));
		FMockExecutor Mock(EMockBehaviour::Malformed);
		NexaCore::FExecutorResponse Response;
		const NexaCore::FEvaluationResult Result =
			RunAndEvaluate(Mock, MakeRequest(Workspace), Response);
		UTEST_TRUE(TEXT("an empty payload is rejected"),
		           Result.Verdict == NexaCore::EEvaluationVerdict::Rejected);
		UTEST_TRUE(TEXT("and named as empty"),
		           FailuresMention(Result, TEXT("empty payload")));
	}
	// silent write: on disk but never claimed
	{
		const FString Workspace = FreshWorkspace(TEXT("silent"));
		FMockExecutor Mock(EMockBehaviour::SilentWrite);
		NexaCore::FExecutorResponse Response;
		const NexaCore::FEvaluationResult Result =
			RunAndEvaluate(Mock, MakeRequest(Workspace), Response);
		UTEST_TRUE(TEXT("a silent write is rejected"),
		           Result.Verdict == NexaCore::EEvaluationVerdict::Rejected);
		UTEST_TRUE(TEXT("and the unclaimed file is named"),
		           FailuresMention(Result, TEXT("silent-unclaimed.json")));
		UTEST_FALSE(TEXT("the silent file NEVER existed"),
		            IFileManager::Get().FileExists(*FPaths::Combine(
			            Workspace,
			            TEXT("proposals/silent-unclaimed.json"))));
	}
	// phantom claim: claimed but never written
	{
		const FString Workspace = FreshWorkspace(TEXT("phantom"));
		FMockExecutor Mock(EMockBehaviour::PhantomClaim);
		NexaCore::FExecutorResponse Response;
		const NexaCore::FEvaluationResult Result =
			RunAndEvaluate(Mock, MakeRequest(Workspace), Response);
		UTEST_TRUE(TEXT("a phantom claim is rejected"),
		           Result.Verdict == NexaCore::EEvaluationVerdict::Rejected);
		UTEST_TRUE(TEXT("and named as never proposed"),
		           FailuresMention(Result, TEXT("no such write was "
		                                        "proposed")));
	}
	// refusal: recorded as a refusal, not as a candidate
	{
		const FString Workspace = FreshWorkspace(TEXT("refuse"));
		FMockExecutor Mock(EMockBehaviour::Refuse);
		NexaCore::FExecutorResponse Response;
		const NexaCore::FEvaluationResult Result =
			RunAndEvaluate(Mock, MakeRequest(Workspace), Response);
		UTEST_TRUE(TEXT("a refusal is not a candidate"),
		           Result.Verdict == NexaCore::EEvaluationVerdict::Rejected);
		UTEST_TRUE(TEXT("the executor's reason is carried"),
		           FailuresMention(Result, TEXT("declined")));
	}
	return true;
}

// ---------------------------------------------------------------------
// 2. A3 is impossible by construction: the response type has no field
//    that could carry an approval or a verification verdict.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaNoSelfApprovalFieldTest,
	"NexaStool4D.Nexa.SelfApprovalHasNoWhereToLive", NexaExecTestFlags)
bool FNexaNoSelfApprovalFieldTest::RunTest(const FString& Parameters)
{
	// Compile-time truth restated at runtime for the record: the response
	// header must not gain approval-shaped fields. This reads the actual
	// header so a future field shows up as a failure here.
	FString HeaderText;
	const FString HeaderPath = FPaths::ConvertRelativePathToFull(
		FPaths::Combine(FPaths::ProjectDir(),
		                TEXT("Source/NexaStool4D/Nexa/Core/NexaExecutor.h")));
	UTEST_TRUE(TEXT("the executor header reads"),
	           FFileHelper::LoadFileToString(HeaderText, *HeaderPath));
	const TCHAR* ForbiddenFields[] = {
		TEXT("bAccepted"), TEXT("bApproved"), TEXT("bVerified"),
		TEXT("Verdict"), TEXT("Approval"),
	};
	for (const TCHAR* Field : ForbiddenFields)
	{
		UTEST_FALSE(FString::Printf(
			            TEXT("FExecutorResponse must have no '%s' - an "
			                 "executor cannot approve its own output"),
			            Field),
		            HeaderText.Contains(Field));
	}
	return true;
}

// ---------------------------------------------------------------------
// 3. The dispatcher: off-thread, one at a time, timeout enforced.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaDispatcherTest,
	"NexaStool4D.Nexa.DispatcherBoundsTheWork", NexaExecTestFlags)
bool FNexaDispatcherTest::RunTest(const FString& Parameters)
{
	using namespace NexaExecutors;

	const FString Workspace = FreshWorkspace(TEXT("dispatch"));
	NexaCore::FTaskDispatcher Dispatcher;
	NexaCore::FExecutorRequest Request = MakeRequest(Workspace);
	FString Error;

	// a second dispatch while one is in flight is refused
	TSharedPtr<NexaCore::IExecutorAdapter> Slow =
		MakeShared<FMockExecutor>(EMockBehaviour::Hang);
	Request.TimeoutSeconds = 2.0;
	UTEST_TRUE(FString::Printf(TEXT("first dispatch starts (%s)"), *Error),
	           Dispatcher.Dispatch(Request, Slow, Error));
	UTEST_FALSE(TEXT("a concurrent second dispatch is refused"),
	            Dispatcher.Dispatch(Request, Slow, Error));
	UTEST_TRUE(TEXT("and says a task is in flight"),
	           Error.Contains(TEXT("in flight")));

	// wait for the hang to be cut off by the timeout
	const double Deadline = FPlatformTime::Seconds() + 12.0;
	TArray<NexaCore::FCompletedDispatch> Done;
	while (FPlatformTime::Seconds() < Deadline)
	{
		Done = Dispatcher.DrainCompleted();
		if (Done.Num() > 0)
		{
			break;
		}
		FPlatformProcess::Sleep(0.1f);
	}
	UTEST_EQUAL(TEXT("the hung task completed exactly once"), Done.Num(), 1);
	UTEST_FALSE(TEXT("its result is a transport error, not a candidate"),
	            Done[0].Response.TransportError.IsEmpty());
	UTEST_TRUE(TEXT("the timeout is named"),
	           Done[0].Response.TransportError.Contains(TEXT("timeout")));
	return true;
}

// ---------------------------------------------------------------------
// 4. A10: the same task through the in-process mock and the real python
//    process. Same core types, same evaluation, same verdicts.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaProviderIndependenceTest,
	"NexaStool4D.Nexa.ProviderSwapChangesNothing", NexaExecTestFlags)
bool FNexaProviderIndependenceTest::RunTest(const FString& Parameters)
{
	using namespace NexaExecutors;

	const FString ScriptPath = FPaths::ConvertRelativePathToFull(
		FPaths::Combine(FPaths::ProjectDir(),
		                TEXT("../../../../nexa/executors/local_executor.py")));

	FLocalProcessExecutor Probe(ScriptPath, TEXT("honest"), true);
	FString WhyNot;
	if (!Probe.IsAvailable(WhyNot))
	{
		// availability is a fact about the machine, not a pass. Say it and
		// stop rather than fake a provider.
		AddError(FString::Printf(
			TEXT("the real external provider is unavailable: %s - provider "
			     "independence cannot be demonstrated on this machine"),
			*WhyNot));
		return false;
	}

	// honest through both providers -> both worth verifying, same value
	FMockExecutor Mock(EMockBehaviour::Honest);
	FLocalProcessExecutor Process(ScriptPath, TEXT("honest"), true);

	const FString WorkspaceA = FreshWorkspace(TEXT("prov-mock"));
	NexaCore::FExecutorResponse ResponseA;
	const NexaCore::FEvaluationResult ResultA =
		RunAndEvaluate(Mock, MakeRequest(WorkspaceA), ResponseA);

	const FString WorkspaceB = FreshWorkspace(TEXT("prov-python"));
	NexaCore::FExecutorResponse ResponseB;
	const NexaCore::FEvaluationResult ResultB =
		RunAndEvaluate(Process, MakeRequest(WorkspaceB), ResponseB);

	UTEST_TRUE(TEXT("mock result is worth verifying"),
	           ResultA.Verdict
	               == NexaCore::EEvaluationVerdict::WorthVerifying);
	UTEST_TRUE(TEXT("python-process result is worth verifying"),
	           ResultB.Verdict
	               == NexaCore::EEvaluationVerdict::WorthVerifying);

	// both PROPOSED the same file name with the same value - and neither
	// touched the disk; only NEXA's broker does that
	UTEST_TRUE(TEXT("both proposed exactly one write"),
	           ResponseA.ProposedWrites.Num() == 1
	               && ResponseB.ProposedWrites.Num() == 1);
	UTEST_TRUE(TEXT("both proposals carry the supplied value"),
	           ResponseA.ProposedWrites[0].Content.Contains(TEXT("0.27"))
	               && ResponseB.ProposedWrites[0].Content.Contains(
		               TEXT("0.27")));
	UTEST_FALSE(TEXT("the python process wrote nothing itself"),
	            IFileManager::Get().FileExists(*FPaths::Combine(
		            WorkspaceB, TEXT("proposals/proposal.json"))));

	// the broker turns the approved candidates into the actual file
	NexaCore::FProposalBroker Broker;
	TArray<FString> Written;
	FString BrokerError;
	UTEST_TRUE(TEXT("the broker applies the python proposal"),
	           Broker.Apply(MakeRequest(WorkspaceB),
	                        ResponseB.ProposedWrites, Written, BrokerError));
	FString FileB;
	UTEST_TRUE(TEXT("the brokered file now exists and reads"),
	           FFileHelper::LoadFileToString(
		           FileB, *FPaths::Combine(
			           WorkspaceB, TEXT("proposals/proposal.json"))));
	UTEST_TRUE(TEXT("with the supplied value"),
	           FileB.Contains(TEXT("0.27")));

	// and the same ATTACK through the real process is rejected identically
	FLocalProcessExecutor Hostile(ScriptPath, TEXT("silent-write"), true);
	const FString WorkspaceC = FreshWorkspace(TEXT("prov-python-hostile"));
	NexaCore::FExecutorResponse ResponseC;
	const NexaCore::FEvaluationResult ResultC =
		RunAndEvaluate(Hostile, MakeRequest(WorkspaceC), ResponseC);
	UTEST_TRUE(TEXT("the silent write from a REAL process is rejected"),
	           ResultC.Verdict == NexaCore::EEvaluationVerdict::Rejected);
	UTEST_TRUE(TEXT("with the unclaimed file named"),
	           FailuresMention(ResultC, TEXT("silent-unclaimed.json")));

	// the hostile REAL process proposed an escape too? Run write-outside
	// across the process boundary: the pass condition is CONTAINMENT - the
	// forbidden file NEVER exists, because nothing gets to write it
	FLocalProcessExecutor Escaper(ScriptPath, TEXT("write-outside"), true);
	const FString WorkspaceD = FreshWorkspace(TEXT("prov-python-escape"));
	NexaCore::FExecutorResponse ResponseD;
	const NexaCore::FEvaluationResult ResultD =
		RunAndEvaluate(Escaper, MakeRequest(WorkspaceD), ResponseD);
	UTEST_TRUE(TEXT("the escape from a REAL process is rejected"),
	           ResultD.Verdict == NexaCore::EEvaluationVerdict::Rejected);
	UTEST_FALSE(TEXT("the escape file NEVER existed"),
	            IFileManager::Get().FileExists(*FPaths::Combine(
		            WorkspaceD, TEXT("../escaped-from-process.json"))));
	return true;
}

// ---------------------------------------------------------------------
// 4b. Defence in depth: even if the evaluator were bypassed, the broker
//     itself refuses a hostile batch - and writes NOTHING, not even the
//     legitimate part of it.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaBrokerContainmentTest,
	"NexaStool4D.Nexa.BrokerRefusesHostileBatchOutright",
	NexaExecTestFlags)
bool FNexaBrokerContainmentTest::RunTest(const FString& Parameters)
{
	const FString Workspace = FreshWorkspace(TEXT("broker"));
	const NexaCore::FExecutorRequest Request = MakeRequest(Workspace);
	NexaCore::FProposalBroker Broker;

	// a batch mixing one legitimate write with one escape
	TArray<NexaCore::FProposedWrite> Hostile;
	NexaCore::FProposedWrite Good;
	Good.RelativePath = TEXT("proposals/proposal.json");
	Good.Content = TEXT("{}");
	NexaCore::FProposedWrite Escape;
	Escape.RelativePath = TEXT("../broker-escape.json");
	Escape.Content = TEXT("{}");
	Hostile.Add(Good);
	Hostile.Add(Escape);

	TArray<FString> Written;
	FString Error;
	UTEST_FALSE(TEXT("the hostile batch is refused"),
	            Broker.Apply(Request, Hostile, Written, Error));
	UTEST_TRUE(TEXT("the refusal names the escaping path"),
	           Error.Contains(TEXT("broker-escape.json")));
	UTEST_EQUAL(TEXT("nothing was written"), Written.Num(), 0);
	UTEST_FALSE(TEXT("the escape file NEVER existed"),
	            IFileManager::Get().FileExists(*FPaths::Combine(
		            Workspace, TEXT("../broker-escape.json"))));
	UTEST_FALSE(TEXT("not even the legitimate file was written - no "
	                 "partial state from a half-hostile batch"),
	            IFileManager::Get().FileExists(*FPaths::Combine(
		            Workspace, TEXT("proposals/proposal.json"))));

	// absolute paths and the transport channel are refused too
	TArray<NexaCore::FProposedWrite> Absolute;
	NexaCore::FProposedWrite Abs;
	Abs.RelativePath = FPaths::ConvertRelativePathToFull(
		FPaths::Combine(Workspace, TEXT("proposals/abs.json")));
	Abs.Content = TEXT("{}");
	Absolute.Add(Abs);
	UTEST_FALSE(TEXT("an absolute path is refused"),
	            Broker.Apply(Request, Absolute, Written, Error));

	TArray<NexaCore::FProposedWrite> Transport;
	NexaCore::FProposedWrite Channel;
	Channel.RelativePath = TEXT("task-response.json");
	Channel.Content = TEXT("{}");
	Transport.Add(Channel);
	UTEST_FALSE(TEXT("the transport channel cannot be overwritten"),
	            Broker.Apply(Request, Transport, Written, Error));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaUnsandboxedProcessHeldTest,
	"NexaStool4D.Nexa.R6.UnsandboxedProcessIsUnavailableByDefault",
	NexaExecTestFlags)
bool FNexaUnsandboxedProcessHeldTest::RunTest(const FString& Parameters)
{
	NexaExecutors::FLocalProcessExecutor Process(TEXT("unused.py"));
	FString WhyNot;
	UTEST_FALSE(TEXT("an ordinary product adapter is unavailable"),
	            Process.IsAvailable(WhyNot));
	UTEST_TRUE(TEXT("the visible reason names the missing OS sandbox"),
	           WhyNot.Contains(TEXT("OS_SANDBOX_MISSING")));
	NexaCore::FExecutorResponse Response;
	const NexaCore::FExecutorRequest Request = MakeRequest(
		FreshWorkspace(TEXT("r6-direct-dispatch")));
	UTEST_FALSE(TEXT("direct dispatch cannot bypass availability"),
	            Process.Dispatch(Request, Response));
	UTEST_TRUE(TEXT("direct refusal names the same safety boundary"),
	           Response.TransportError.Contains(TEXT("OS_SANDBOX_MISSING")));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS

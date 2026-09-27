#include <algorithm>
#include <memory>
#include <string>
#include "nexa/planning/capability.hpp"
#include "../support/harness.hpp"
using namespace nexa::planning;

// A capability provider for one domain. It answers "can I do this?" from its own knowledge; the registry never
// inspects the subject itself, which is what keeps category logic out of the pipeline.
struct DomainProvider final : IPlanningProvider {
  std::string id, handles;
  DomainProvider(std::string i, std::string h) : id(std::move(i)), handles(std::move(h)) {}
  CapabilityDescriptor describe() const override { return {id, "1", {"semantic-parts"}, true, false}; }
  double suitability(const nexa::intent::IntentDocument& i) const override { return i.subject == handles ? 0.9 : 0.0; }
  PlanResult plan(const nexa::intent::IntentDocument& i) override {
    CreationPlan p; p.purpose = i.purpose; p.strategy = "parametric-assembly";
    p.entities.push_back({"root", i.subject, "physical.assembly", "", {}});
    p.entities.push_back({"part_a", i.subject + " body", "physical.part", "root", {}});
    p.entities.push_back({"part_b", i.subject + " fitting", "physical.part", "root", {}});
    p.relations.push_back({"attached_to", "part_a", "part_b", {}});
    return {true, p, {}, {}};
  }
};
struct Provider final : IPlanningProvider {
  std::string id; double score; bool invalid;
  Provider(std::string i,double s,bool b):id(std::move(i)),score(s),invalid(b){}
  CapabilityDescriptor describe() const override { return {id,"1",{"semantic-parts","time"},true,true}; }
  double suitability(const nexa::intent::IntentDocument&) const override { return score; }
  PlanResult plan(const nexa::intent::IntentDocument& i) override {
    CreationPlan p; p.purpose=i.purpose; p.strategy="progressive";
    p.entities.push_back({"root",invalid?"":i.subject,"physical.assembly","",{}});
    return {true,p,{},{}};
  }
};
int main(int argc,char** argv) {
  nexa::test::Harness h; nexa::intent::IntentDocument i; i.source_prompt="build it"; i.subject="requested thing"; i.purpose="fulfil requested use"; i.confidence=.8;
  CapabilityRegistry empty; auto none=empty.createPlan(i);
  h.control("F5_1_no_provider_returns_exact_limitation",!none.ok&&none.error_code=="CAPABILITY_UNAVAILABLE");
  CapabilityRegistry registry; registry.add(std::make_shared<Provider>("lower",.3,false)); registry.add(std::make_shared<Provider>("best",.9,false));
  auto plan=registry.createPlan(i);
  h.check("P5_1_highest_suitability_provider_selected",plan.ok&&plan.plan.provider_id=="best");
  h.check("P5_2_plan_preserves_purpose",plan.ok&&plan.plan.purpose==i.purpose);
  h.check("P5_3_plan_has_strategy_and_semantic_entity",plan.ok&&plan.plan.strategy=="progressive"&&plan.plan.entities.size()==1);
  CapabilityRegistry bad; bad.add(std::make_shared<Provider>("bad",1.0,true)); auto rejected=bad.createPlan(i);
  h.control("F5_2_invalid_provider_plan_rejected",!rejected.ok&&rejected.error_code=="INVALID_CREATION_PLAN");

  // ---- one planner, four unrelated domains, no category logic in the pipeline
  CapabilityRegistry all;
  all.add(std::make_shared<DomainProvider>("furniture", "chair"));
  all.add(std::make_shared<DomainProvider>("rooms", "classroom"));
  all.add(std::make_shared<DomainProvider>("mechanisms", "engine"));
  all.add(std::make_shared<DomainProvider>("anatomy", "skeleton"));
  struct Case { const char* subject; const char* provider; };
  const Case cases[] = {{"chair", "furniture"}, {"classroom", "rooms"}, {"engine", "mechanisms"}, {"skeleton", "anatomy"}};
  bool allDomains = true; std::string domainDetail;
  for (const Case& c : cases) {
    nexa::intent::IntentDocument d; d.source_prompt = "make one"; d.subject = c.subject; d.purpose = "serve its use"; d.confidence = .7;
    PlanResult r = all.createPlan(d);
    if (!r.ok || r.plan.provider_id != c.provider || r.plan.entities.empty()) { allDomains = false; domainDetail = c.subject; break; }
  }
  h.check("P5_4_one_registry_plans_furniture_rooms_mechanisms_and_anatomy", allDomains, "failed on: " + domainDetail);
  nexa::intent::IntentDocument unknown; unknown.source_prompt = "make one"; unknown.subject = "weather system"; unknown.purpose = "serve its use"; unknown.confidence = .7;
  PlanResult unsupported = all.createPlan(unknown);
  h.control("F5_3_unsupported_request_is_named_precisely",
            !unsupported.ok && unsupported.error_code == "CAPABILITY_UNAVAILABLE" && !unsupported.detail.empty());

  // ---- a plan can be inspected and resumed
  nexa::intent::IntentDocument mech; mech.source_prompt = "make one"; mech.subject = "engine"; mech.purpose = "turn fuel into motion"; mech.confidence = .9;
  PlanResult planned = all.createPlan(mech);
  const nexa::foundation::Json wire = planned.plan.toJson();
  CreationPlan reloaded = CreationPlan::fromJson(wire);
  h.check("P5_5_plan_survives_a_write_and_read_round_trip",
          planned.ok && reloaded.toJson() == wire && reloaded.validate().empty());
  const auto lines = planned.plan.inspection();
  bool readable = lines.size() >= 3 && lines[0].find("turn fuel into motion") != std::string::npos;
  h.check("P5_6_plan_can_be_read_by_a_person", readable);
  PlanProgress progress; progress.steps_completed = 1; progress.created_keys.push_back(planned.plan.entities.front().key);
  const auto remaining = progress.remainingKeys(reloaded);
  h.check("P5_7_resuming_skips_finished_work",
          remaining.size() + 1 == reloaded.entities.size() &&
          std::find(remaining.begin(), remaining.end(), planned.plan.entities.front().key) == remaining.end());
  PlanProgress restored = PlanProgress::fromJson(progress.toJson());
  h.check("P5_8_progress_survives_a_write_and_read_round_trip",
          restored.steps_completed == 1 && restored.created_keys == progress.created_keys);
  PlanProgress noProgress;
  h.control("F5_4_no_progress_means_all_work_remains", noProgress.remainingKeys(reloaded).size() == reloaded.entities.size());

  return h.finish(argc>1?argv[1]:"planning-result.json");
}

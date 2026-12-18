#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "RepairLoop.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPPFirstLight,"PastPerihelion.FirstLight.RepairLoop",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FPPFirstLight::RunTest(const FString&) {
    FRepairLoop L;
    TestTrue(TEXT("No entry before power"),L.Apply(ERepairAction::Enter)==ERepairResult::Unchanged);
    TestTrue(TEXT("No hatch before power"),L.Apply(ERepairAction::Hatch)==ERepairResult::NoPower);
    TestTrue(TEXT("Power restores"),L.Apply(ERepairAction::Generator)==ERepairResult::Changed);
    TestTrue(TEXT("Repeated power ignored"),L.Apply(ERepairAction::Generator)==ERepairResult::Unchanged);
    TestTrue(TEXT("No early completion"),L.Apply(ERepairAction::Enter)==ERepairResult::Unchanged);
    TestTrue(TEXT("Hatch repairs"),L.Apply(ERepairAction::Hatch)==ERepairResult::Changed);
    TestTrue(TEXT("Room crossing completes"),L.Apply(ERepairAction::Enter)==ERepairResult::Changed);
    TestTrue(TEXT("No duplicate completion"),L.Apply(ERepairAction::Enter)==ERepairResult::Unchanged && L.Stage==ERepairStage::Safe);
    return true;
}
#endif
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "RepairLoop.h"
#include "ColdCircuit.h"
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
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPPReserve,"PastPerihelion.ColdStart.Circuit",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FPPReserve::RunTest(const FString&){
    for(int i=0;i<8;i++){
        TestTrue(TEXT("Only pump + lock fits reserve"),PPCold::Live(i)==(i==5));
        TestTrue(TEXT("An open contact cannot become a saved live bus"),PPCold::Valid(3,i,86,0)==(i==5));
    }
    for(int p=PPCold::Low;p<=PPCold::High;p++){
        int cursor=p;
        for(int j=0;j<48&&cursor!=PPCold::Target;++j)cursor=PPCold::Nudge(cursor,cursor>PPCold::Target?2:1);
        TestTrue(TEXT("Every pressure is recoverable"),cursor==PPCold::Target);
    }
    return true;
}
#endif
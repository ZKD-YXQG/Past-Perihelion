#pragma once
// Standalone progression; presentation and proximity checks live in the Unreal world.
enum class ERepairStage : unsigned char { Dark, Powered, HatchOpen, Safe };
enum class ERepairAction : unsigned char { Generator, Hatch, Enter };
enum class ERepairResult : unsigned char { Changed, NoPower, Unchanged };
struct FRepairLoop {
    ERepairStage Stage = ERepairStage::Dark;
    constexpr ERepairResult Apply(ERepairAction A) {
        if(A==ERepairAction::Hatch && Stage==ERepairStage::Dark) return ERepairResult::NoPower;
        if(A==ERepairAction::Generator && Stage==ERepairStage::Dark) Stage=ERepairStage::Powered;
        else if(A==ERepairAction::Hatch && Stage==ERepairStage::Powered) Stage=ERepairStage::HatchOpen;
        else if(A==ERepairAction::Enter && Stage==ERepairStage::HatchOpen) Stage=ERepairStage::Safe;
        else return ERepairResult::Unchanged;
        return ERepairResult::Changed;
    }
};
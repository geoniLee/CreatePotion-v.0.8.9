#include "GameInstance/Subsystem/CPToolProgressSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

FCPToolProgressSaveData UCPToolProgressSubsystem::GetSaveData() const
{
    FCPToolProgressSaveData SaveData;
    SaveData.ToolLevels = ToolLevels;
    return SaveData;
}

void UCPToolProgressSubsystem::LoadSaveData(const FCPToolProgressSaveData& SaveData)
{
    ToolLevels = SaveData.ToolLevels;
}

void UCPToolProgressSubsystem::ResetData()
{
    ToolLevels.Reset();
}

int32 UCPToolProgressSubsystem::GetToolLevel(ECPHarvestTool Tool) const
{
    const int32* Level = ToolLevels.Find(Tool);
    return Level ? FMath::Max(0, *Level) : 0;
}

void UCPToolProgressSubsystem::SetToolLevel(ECPHarvestTool Tool, int32 NewLevel)
{
   if (Tool == ECPHarvestTool::None) return;

    const int32 Level = FMath::Max(0, NewLevel);
    const int32* Current = ToolLevels.Find(Tool);
    if (Current && *Current == Level) return;

    // Add 뒤에는 Current가 가리키던 자리가 바뀔 수 있어 값을 먼저 꺼내 둔다
    const int32 OldLevel = Current ? FMath::Max(0, *Current) : 0;

    ToolLevels.Add(Tool, Level);
    OnToolLevelChanged.Broadcast(Tool, Level);

    if (OldLevel == 0 && Level > 0) OnToolUnlocked.Broadcast(Tool);
}

void UCPToolProgressSubsystem::RegisterStartLevel(ECPHarvestTool Tool, int32 StartLevel)
{
    if (Tool == ECPHarvestTool::None || ToolLevels.Contains(Tool)) return;
    ToolLevels.Add(Tool, FMath::Max(0, StartLevel));
}

#if !UE_BUILD_SHIPPING
// 테스트용 콘솔 명령: CP.SetToolLevel Axe 2
static FAutoConsoleCommandWithWorldAndArgs GCPSetToolLevelCommand(
    TEXT("CP.SetToolLevel"),
    TEXT("Set a harvest tool level. Usage: CP.SetToolLevel <Axe|Pickaxe|Hoe> <Level> (0 = locked)"),
    FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
    {
        UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
        UCPToolProgressSubsystem* Progress = GI ? GI->GetSubsystem<UCPToolProgressSubsystem>() : nullptr;
        const int64 ToolValue = Args.Num() == 2
            ? StaticEnum<ECPHarvestTool>()->GetValueByNameString(Args[0]) : INDEX_NONE;

        if (!Progress || ToolValue == INDEX_NONE
            || ToolValue == static_cast<int64>(ECPHarvestTool::None) || !Args[1].IsNumeric())
        {
            UE_LOG(LogTemp, Warning, TEXT("Usage: CP.SetToolLevel <Axe|Pickaxe|Hoe> <Level>"));
            return;
        }

        const ECPHarvestTool Tool = static_cast<ECPHarvestTool>(ToolValue);
        Progress->SetToolLevel(Tool, FCString::Atoi(*Args[1]));
        UE_LOG(LogTemp, Log, TEXT("Tool %s level = %d"), *Args[0], Progress->GetToolLevel(Tool));
    }));
#endif
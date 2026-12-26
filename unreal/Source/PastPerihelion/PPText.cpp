#include "PPText.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"

namespace {
    bool PreviewLocale(){
        return FParse::Param(FCommandLine::Get(),TEXT("PPEnglish")) || FParse::Param(FCommandLine::Get(),TEXT("PPChinese"));
    }
    bool& EnglishSetting(){
        static bool UseEnglish=[](){
            if(PreviewLocale())return FParse::Param(FCommandLine::Get(),TEXT("PPEnglish"));
            bool Value=false;
            if(GConfig)GConfig->GetBool(TEXT("Perihelion.Interface"),TEXT("English"),Value,GGameUserSettingsIni);
            return Value;
        }();
        return UseEnglish;
    }
}
bool PPText::English(){return EnglishSetting();}
void PPText::Toggle(){
    bool& On=EnglishSetting();On=!On;
    if(!PreviewLocale()&&GConfig){
        GConfig->SetBool(TEXT("Perihelion.Interface"),TEXT("English"),On,GGameUserSettingsIni);
        GConfig->Flush(false,GGameUserSettingsIni);
    }
    UE_LOG(LogTemp,Display,TEXT("PP_LOCALE %s"),On?TEXT("en"):TEXT("zh"));
}

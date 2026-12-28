// SPDX-License-Identifier: MIT
#include "PrismPaint.h"
#include "PrismGathering.h"
#include "PPShip.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Camera/PlayerCameraManager.h"
#include "ProceduralMeshComponent.h"

namespace {
const FVector WardCamera(0.,0.,209000.);
constexpr int32 IdOf(int32 i){return 65+i*4;}
constexpr float PrimeTime=.83f;
}

void APrismPawn::BuildTriage(){
    const auto where=WardCamera;
    Clinic=Group(where);
    Ship->MountModel(Clinic,TEXT("SiteCabin"));
    Bed=Ship->MountModel(Clinic,TEXT("SiteCradle"));
    ReturnPad=Ship->MountModel(Clinic,TEXT("SiteRecline"));
    if(ReturnPad)ReturnPad->SetVisibility(false);
    if(Bed)PrivacyFilm=Bed->GetMaterial(11);
    ClearFilm=Materials.FindRef(TEXT("ReturnGlass"));
    Cleaner=Ship->MountModel(Clinic,TEXT("SiteCleaner"));
    if(Cleaner){
        // K-04 is immobilised at the return socket. It is visible on only one feed.
        Cleaner->SetRelativeLocationAndRotation({-38.,177.,.3},FRotator(0.,178.,0.));
    }
    for(int32 i=0;i<3;i++){
        const FString tag=FString::Printf(TEXT("SiteBay%03d"),IdOf(i));
        BedTags.Add(Ship->MountModel(Clinic,tag));
    }
    auto* key=NewObject<UDirectionalLightComponent>(Clinic);
    Clinic->AddInstanceComponent(key);
    key->SetupAttachment(Clinic->GetRootComponent());
    key->SetRelativeRotation(FVector(.87,.39,-.71).Rotation());
    key->SetLightColor({.763f,.895f,1.f});
    key->SetIntensity(Handheld?2.5f:.61f);
    key->SetCastShadows(false);key->RegisterComponent();
    Lamp7(Clinic,{-134.,-127.,273.},{.72f,.914f,1.f},5571,382.);
    Lamp7(Clinic,{12.,123.,265.},{1.f,.619f,.34f},5190,298.);
    Lamp7(Clinic,{-283.,121.,133.},{.424f,.638f,.81f},1912,514.);
    Lamp7(Clinic,{-55.,-28.,313.},{.81f,.944f,1.f},1486,272.);
    auto* led=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/FirstLight/MF_Glow.MF_Glow"));
    auto* reading=UMaterialInstanceDynamic::Create(led,this);
    reading->SetVectorParameterValue(TEXT("Color"),FLinearColor(.411f,4.27f,2.97f));
    BeatMarker=Solid(Clinic,{},{1.07,1.61,1.61},reading,true);
    BeatMarker->SetCastShadow(false);
    BedLight=Lamp7(Clinic,{-113.,-47.,96.},{.2f,1.f,.8f},628,198.);
    UE_LOG(LogTemp,Display,TEXT("TRIAGE_READY pods=%d cart=%d"),BedTags.Num(),Cleaner!=nullptr);
}

void APrismPawn::TriageTick(float dt){
    if(!Clinic||!Bed||!BedLight||BedTags.Num()!=3)return;
    const int32 view=FMath::Clamp(Choice,0,2);
    const bool vacant=J.S.A[view].Awake!=0;
    const float power=Down.Op==PrismUI::Wake&&Down.Arg==view?FMath::Clamp(HoldTime/PrimeTime,0.f,1.f):0.f;
    const float target=vacant?0.f:power;
    if(PreviousBed!=view){
        PreviousBed=view;Warmth=0;
        // These are hard cuts between separate sensors. Do not reproject
        // the last occupant or the previous LED number into this room.
        if(auto* pc=GetWorld()->GetFirstPlayerController();pc&&pc->PlayerCameraManager)
            pc->PlayerCameraManager->SetGameCameraCutThisFrame();
        for(int32 i=0;i<3;i++)if(BedTags[i])BedTags[i]->SetVisibility(i==view);
        if(Cleaner)Cleaner->SetVisibility(view==0);
    }
    // After the crew member exits, seal the hood but leave the privacy
    // film clear for a liner check. Never put a pulse over an empty bed.
    if(ReturnPad&&PrivacyFilm&&ClearFilm&&ReturnPad->IsVisible()!=vacant){
        Bed->SetMaterial(11,vacant?ClearFilm.Get():PrivacyFilm.Get());
        ReturnPad->SetVisibility(vacant);
    }
    Warmth=FMath::FInterpTo(Warmth,target,dt,14.f);
    const double t=Uptime;
    const double beat=FMath::Frac(t*(.463+.017*view)+.084*2.2);
    const float pulse=vacant?0.f:float(FMath::Exp(-FMath::Square((beat-.53)*18.))+.2*FMath::Exp(-FMath::Square((beat-.328)*24.)));
    const FLinearColor idle=vacant?FLinearColor(.018f,.033f,.035f):FLinearColor(.131f,.876f,.736f);
    const FLinearColor tone=FMath::Lerp(idle,FLinearColor(1.f,.451f,.125f),Warmth);
    if(auto* trace=Cast<UMaterialInstanceDynamic>(Bed->GetMaterial(7))){
        trace->SetVectorParameterValue(TEXT("Color"),tone*(.873f+.37f*pulse+Warmth*.91f));
    }
    if(auto* lens=Cast<UMaterialInstanceDynamic>(PrivacyFilm.Get())){
        lens->SetVectorParameterValue(TEXT("Warming"),tone*(.037f+.063f*pulse+.247f*Warmth));
    }
    if(BeatMarker){
        BeatMarker->SetVisibility(!vacant);
        if(!vacant){
            // Same trace and swept marker as the last shot in the film.
            const double u=FMath::Frac(t*(.463+.017*view)/2.2+.084);
            const double v=FMath::Frac(2.2*u);
            auto bell=[v](double centre,double spread){return FMath::Exp(-FMath::Square((v-centre)/spread));};
            const double amp=.281*bell(.53,.027)-.139*bell(.58,.034)+.053*bell(.37,.055)+.061*bell(.76,.089);
            const FVector sensor(-59.81,48.*(.52*u-.45),-15.4+19.1*amp);
            BeatMarker->SetRelativeLocation(FVector(-7.2,0.,143.1)+FRotator(-FMath::RadiansToDegrees(.344),0.,0.).RotateVector(sensor));
        }
    }
    BedLight->SetLightColor(tone);
    BedLight->SetIntensity(vacant?257.f:336.f+400.f*pulse+2204.f*Warmth);
    // Fixed cameras bolted to the opposing bulkheads. Do not fly through the
    // sealed doors when selecting another survivor, even on fast switches.
    const double aspect=FMath::Clamp(Screen.X/FMath::Max(Screen.Y,1.),1.,4.9);
    const double halfWidth=FMath::Max(348.,213.*aspect);
    const double distance=487.+view*6.;
    const double offset=-.226*halfWidth;
    const double y=19.-31.*view;
    const float fov=float(FMath::RadiansToDegrees(2.*FMath::Atan(halfWidth/distance)));
    Look(WardCamera+FVector(-distance,y,156.+4.*view),
         WardCamera+FVector(0.,offset,162.),fov,float(view-1)*.51f);
}

namespace P7Draw {
void Frame::crew(){
    const int32 pick=FMath::Clamp(Q.Choice,0,2);
    const auto& focus=S.A[pick];
    const auto reason=S.AllowWake(pick);
    const C tone=CrewColor(pick);
    // A live, individually isolated bay on the right. Leave the actual lens,
    // release mechanism and pulse monitor unobscured at all aspect ratios.
    const float left=FMath::Max(42.f,.048f*W),w=572.f;
    const float x=left+28.f,y=Y-383.f+14.f*(1-In);
    const float r=w-56.f;
    fade(0,0,left+w+119,D,A(Black,.72f),true);
    panel(left,y,w,766,tone,.91f);
    heading(x,y+23,r,!S.Started?PP_WORD("先叫醒谁？","Who wakes first?"):PP_WORD("三名幸存者","The survivors"),
            TEXT("07   /   CRYOGENICS    ·    03 CONTACTS"),tone);
    for(int32 i=0;i<3;i++){
        const auto& a=S.A[i];
        const float row=y+115+i*144.f;
        const C accent=CrewColor(i);
        const bool chosen=pick==i;
        const bool hot=hit(x,row,r,135.f,U::PickUnit,i);
        rect(x,row,r,135,A(chosen?accent:White,chosen?.131f:hot?.107f:.042f));
        portrait(i,x+12,row+12,111,chosen||hot?1.f:.784f);
        if(chosen||hot){
            rim(x,row,r,135,A(accent,chosen?.866f:.517f),1.34f);
            rect(x,row,3.1f,135,accent);
        }
        const float text=x+141;
        const float room=r-152;
        label(N::Name(i),text,row+7,21,Ivory,room-169.f,Strong);
        end(FString::Printf(TEXT("07  /  %03d"),IdOf(i)),x+r-16,row+13,14,accent,147,Mono);
        label(N::Job(i),text,row+40,16,accent,room);
        if(!a.Awake)wrap(N::Aptitude(i),text,row+70,room,15.5f,White,1.44f);
        else{
            label(PP_FORMAT("体力 %.0f    挂虑 %.0f    已完成 %d 项","Stamina %.0f    Stress %.0f    Done %d",100.f-a.Fatigue,a.Stress,a.Jobs),text,row+67,15,White,room);
            bar(text,row+98,room-8,3.2f,(100.f-a.Fatigue)/100.f,accent,true);
            label(i==P::Pilot&&S.AirTime?PP_WORD("驾驶无人机","Piloting"):
                  i!=S.First&&!S.On(P::Passage)?PP_WORD("隔舱支援","Remote support"):N::Process(a.Duty),
                  text,row+106,14,Green,room,Strong);
        }
    }
    const float v=y+562;
    if(!S.Started){
        wrap(PP_WORD("三处舱段已经隔离。救生电源只够复苏一人，其他人将继续休眠。",
             "Three sealed bays. Reserve power can wake one person. The others will stay in stasis."),x,v,r,17,White,1.46f);
    }else if(focus.Awake){
        wrap(N::Aptitude(pick),x,v,r,17,White);
    }else{
        label(PP_WORD("复苏消耗   13 kWh    1.3 L    1 口粮","Revival   13 kWh    1.3 L    1 meal"),x,v-4,17,White,r);
        const FString note=reason==P::NoPath?PP_WORD("修复走廊并接回生命通道后，可复苏第三人。","Repair the corridor and link Life to revive the third."):
            reason==P::NoPower?PP_WORD("先修断路站，并在棱镜空间重连供电通道。","Restore the bus and reconnect Power in the prism."):
            reason!=P::Accepted?N::Denied(reason):PP_WORD("一切就绪，等待主控批准。","Ready for authorisation.");
        wrap(note,x,v+28,r,16,reason==P::Accepted?Jade:Amber,1.4f);
    }
    const float action=y+668;
    if(focus.Awake){
        const bool isolated=!S.Intact(P::Passage)&&pick!=S.First;
        const bool replay=P::AfterRevival(S)>0&&!S.Finish&&!S.Command&&Q.Remote<0;
        button(x,action,replay?r-248:r,65,isolated?PP_WORD("仍在隔离舱","Isolated"):PP_WORD("跟随船员","Follow crew"),
               isolated?0:U::FocusAgent,pick,isolated?Mute:tone,true);
        if(replay)button(x+r-232,action,232,65,PP_WORD("重看会合","Replay reunion"),U::ReplayShot,0,Jade);
    }else{
        button(x,action,r,65,PP_FORMAT("按住复苏  /  %s","Hold to revive  /  %s",N::Name(pick)),
               reason==P::Accepted?U::Wake:0,pick,reason==P::Accepted?tone:Mute,true,PrimeTime,true);
    }
    const float endX=W-left;
    const float bottom=D-88;
    const float tail=332;
    rect(endX-tail,bottom,tail,54,A(Navy,.88f));
    const bool priming=Q.Down.Op==U::Wake&&Q.HoldTime>.02f;
    C lamp=focus.Awake?Mute:priming?Amber:Jade;
    plus(endX-tail+26,bottom+27,7,lamp,2.f);
    label(FString::Printf(TEXT("CAM  %03d"),IdOf(pick)),endX-tail+47,bottom+15,16,Ivory,106,Mono);
    end(focus.Awake?PP_WORD("舱位已空","Vacant"):priming?PP_WORD("复温授权中","Authorising"):PP_WORD("低温维持","In stasis"),
        endX-20,bottom+13,17,lamp,161,Strong);
}
} // namespace P7Draw

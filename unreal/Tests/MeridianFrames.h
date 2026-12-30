// SPDX-License-Identifier: MIT
#pragma once
// Editor only. Uses the rendered game viewport, without Slate, other windows,
// or an input device. Bound the number of copied bitmaps and block on the oldest
// write instead of dropping a frame when the encoder falls behind.
#include "Engine/GameViewportClient.h"
#include "ImageWriteQueue.h"
#include "ImageWriteTask.h"

struct FMeridianFrames {
    IImageWriteQueue* Queue=nullptr;
    TArray<TFuture<bool>> Writes;
    FDelegateHandle Listener;
    bool Good=true;
    int Count=0;
    void Begin(){
        Queue=&FModuleManager::LoadModuleChecked<IImageWriteQueueModule>(TEXT("ImageWriteQueue")).GetWriteQueue();
        Listener=UGameViewportClient::OnScreenshotCaptured().AddRaw(this,&FMeridianFrames::Receive);
    }
    void Flush(int limit){
        while(Writes.Num()>limit){
            const bool ok=Writes[0].IsValid()&&Writes[0].Get();
            Good&=ok;
            Writes.RemoveAt(0,1,EAllowShrinking::No);
        }
    }
    void Receive(int32 w,int32 h,const TArray<FColor>& pixels){
        const FString path=FScreenshotRequest::GetFilename();
        if(w!=1920||h!=1080||pixels.Num()!=w*h||FPaths::GetCleanFilename(path)!=FString::Printf(TEXT("M%05d.png"),Count)){
            Good=false;return;
        }
        Flush(6);
        if(!Good)return;
        auto task=MakeUnique<FImageWriteTask>();
        task->Filename=path;
        task->Format=EImageFormat::PNG;
        task->CompressionQuality=0;
        task->bOverwriteFile=false;
        task->PixelData=MakeUnique<TImagePixelData<FColor>>(FIntPoint(w,h),TArray64<FColor>(pixels.GetData(),pixels.Num()));
        Writes.Add(Queue->Enqueue(MoveTemp(task)));
        ++Count;
    }
    bool End(int expected){
        UGameViewportClient::OnScreenshotCaptured().Remove(Listener);
        Flush(0);
        UE_LOG(LogTemp,Display,TEXT("MERIDIAN_FRAME_QUEUE received=%d ok=%d"),Count,int(Good));
        return Good&&expected==Count;
    }
};

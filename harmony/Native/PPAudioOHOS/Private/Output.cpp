// Stereo sink for UE's spatial mix. Only built in the staged OHOS project.
#include "CoreMinimal.h"
#include "AudioMixer.h"
#include "AudioMixerDevice.h"
#include "Modules/ModuleManager.h"
#include <ohaudio/native_audiostreambuilder.h>
#include <ohaudio/native_audiorenderer.h>
#include <atomic>

namespace Audio
{
class FPerihelionOutput final : public IAudioMixerPlatformInterface
{
    OH_AudioRenderer* Renderer = nullptr;
    bool Initialized = false;
    bool Suspended = false;
    std::atomic<bool> Accept{false};
    // Owned by the single renderer callback, preallocated before Start.
    TArray<uint8> Packet;
    int32 Remaining = 0;
    static thread_local FPerihelionOutput* Pulling;

    static OH_AudioData_Callback_Result Write(OH_AudioRenderer*, void* User, void* Buffer, int32_t Size)
    {
        if (!User || !Buffer || Size <= 0) return AUDIO_DATA_CALLBACK_RESULT_INVALID;
        auto& Device = *static_cast<FPerihelionOutput*>(User);
        auto* Dest = static_cast<uint8*>(Buffer);
        FMemory::Memzero(Dest,Size);
        // The phone can ask for a different number of frames than the UE mixer.
        // Keep the unconsumed tail so no samples are repeated or skipped.
        if (!Device.Accept.load() || !Device.bIsDeviceInitialized) return AUDIO_DATA_CALLBACK_RESULT_VALID;
        while (Size > 0)
        {
            if (Device.Remaining == 0)
            {
                Pulling = &Device;
                Device.ReadNextBuffer();
                Pulling = nullptr;
                if (!Device.Remaining) break;
            }
            const int32 Count = FMath::Min(Size,Device.Remaining);
            FMemory::Memcpy(Dest,Device.Packet.GetData()+Device.Packet.Num()-Device.Remaining,Count);
            Device.Remaining -= Count;
            Size -= Count;
            Dest += Count;
        }
        return AUDIO_DATA_CALLBACK_RESULT_VALID;
    }

public:
    virtual ~FPerihelionOutput() override { TeardownHardware(); }
    virtual FString GetPlatformApi() const override { return TEXT("OHAudio"); }
    virtual FString GetDefaultDeviceName() override { return TEXT("System playback"); }
    virtual bool InitializeHardware() override { Initialized = true; return true; }
    virtual bool IsInitialized() const override { return Initialized; }
    virtual bool TeardownHardware() override
    {
        CloseAudioStream();
        Initialized = false;
        return true;
    }
    virtual FAudioPlatformSettings GetPlatformSettings() const override
    {
        FAudioPlatformSettings Settings;
        Settings.SampleRate = 48000;
        Settings.CallbackBufferFrameSize = 1024;
        Settings.NumBuffers = 6;
        return Settings;
    }
    virtual bool GetOutputDeviceInfo(uint32 Index,FAudioPlatformDeviceInfo& Info) override
    {
        if (Index != 0 && Index != uint32(INDEX_NONE)) return false;
        Info.Reset();
        Info.Name = GetDefaultDeviceName();
        Info.DeviceId = TEXT("default");
        Info.bIsSystemDefault = true;
        Info.NumChannels = 2;
        Info.SampleRate = 48000;
        Info.Format = EAudioMixerStreamDataFormat::Int16;
        Info.OutputChannelArray = {EAudioMixerChannel::FrontLeft,EAudioMixerChannel::FrontRight};
        return true;
    }
    virtual FAudioPlatformDeviceInfo GetPlatformDeviceInfo() const override
    {
        return AudioStreamInfo.DeviceInfo;
    }
    virtual bool OpenAudioStream(const FAudioMixerOpenStreamParams& Params) override
    {
        if (!Initialized || Renderer || !Params.AudioMixer || Params.NumFrames <= 0) return false;
        OH_AudioStreamBuilder* Builder = nullptr;
        if (OH_AudioStreamBuilder_Create(&Builder,AUDIOSTREAM_TYPE_RENDERER) != AUDIOSTREAM_SUCCESS) return false;
        const bool Ok = OH_AudioStreamBuilder_SetSamplingRate(Builder,Params.SampleRate) == AUDIOSTREAM_SUCCESS &&
            OH_AudioStreamBuilder_SetChannelCount(Builder,2) == AUDIOSTREAM_SUCCESS &&
            OH_AudioStreamBuilder_SetSampleFormat(Builder,AUDIOSTREAM_SAMPLE_S16LE) == AUDIOSTREAM_SUCCESS &&
            OH_AudioStreamBuilder_SetEncodingType(Builder,AUDIOSTREAM_ENCODING_TYPE_RAW) == AUDIOSTREAM_SUCCESS &&
            OH_AudioStreamBuilder_SetFrameSizeInCallback(Builder,Params.NumFrames) == AUDIOSTREAM_SUCCESS &&
            OH_AudioStreamBuilder_SetRendererInfo(Builder,AUDIOSTREAM_USAGE_GAME) == AUDIOSTREAM_SUCCESS &&
            OH_AudioStreamBuilder_SetRendererWriteDataCallback(Builder,&Write,this) == AUDIOSTREAM_SUCCESS &&
            OH_AudioStreamBuilder_GenerateRenderer(Builder,&Renderer) == AUDIOSTREAM_SUCCESS;
        OH_AudioStreamBuilder_Destroy(Builder);
        if (!Ok || !Renderer)
        {
            if (Renderer) OH_AudioRenderer_Release(Renderer);
            Renderer = nullptr;
            return false;
        }
        OpenStreamParams = Params;
        AudioStreamInfo.Reset();
        AudioStreamInfo.OutputDeviceIndex = 0;
        AudioStreamInfo.AudioMixer = Params.AudioMixer;
        AudioStreamInfo.NumOutputFrames = Params.NumFrames;
        AudioStreamInfo.NumBuffers = Params.NumBuffers;
        GetOutputDeviceInfo(0,AudioStreamInfo.DeviceInfo);
        AudioStreamInfo.DeviceInfo.SampleRate = Params.SampleRate;
        Packet.SetNumZeroed(Params.NumFrames*2*sizeof(int16));
        AudioStreamInfo.StreamState = EAudioOutputStreamState::Open;
        return true;
    }
    virtual bool StartAudioStream() override
    {
        if (!Renderer || (AudioStreamInfo.StreamState!=EAudioOutputStreamState::Open &&
                AudioStreamInfo.StreamState!=EAudioOutputStreamState::Stopped))return false;
        Remaining = 0;
        BeginGeneratingAudio();
        Accept.store(true);
        if (OH_AudioRenderer_Start(Renderer)==AUDIOSTREAM_SUCCESS) return true;
        Accept.store(false);
        StopGeneratingAudio();
        return false;
    }
    virtual void SubmitBuffer(const uint8* Data) override
    {
        if (Pulling != this || !Data) return;
        FMemory::Memcpy(Packet.GetData(),Data,Packet.Num());
        Remaining = Packet.Num();
    }
    virtual bool StopAudioStream() override
    {
        Accept.store(false);
        if (Renderer && AudioStreamInfo.StreamState==EAudioOutputStreamState::Running)
        {
            OH_AudioRenderer_Stop(Renderer);
            StopGeneratingAudio();
        }
        Suspended = false;
        return true;
    }
    virtual bool CloseAudioStream() override
    {
        StopAudioStream();
        if (Renderer) OH_AudioRenderer_Release(Renderer);
        Renderer = nullptr;
        Packet.Reset();
        AudioStreamInfo.StreamState = EAudioOutputStreamState::Closed;
        return true;
    }
    virtual void SuspendContext() override
    {
        if (Renderer && !Suspended && Accept.load() &&
            OH_AudioRenderer_Pause(Renderer)==AUDIOSTREAM_SUCCESS) Suspended=true;
    }
    virtual void ResumeContext() override
    {
        if (Renderer && Suspended && OH_AudioRenderer_Start(Renderer)==AUDIOSTREAM_SUCCESS) Suspended=false;
    }
};
thread_local FPerihelionOutput* FPerihelionOutput::Pulling=nullptr;
}

class FPerihelionSoundModule final : public IAudioDeviceModule
{
public:
    virtual bool IsAudioMixerModule() const override { return true; }
    virtual Audio::IAudioMixerPlatformInterface* CreateAudioMixerPlatformInterface() override
    {
        return new Audio::FPerihelionOutput();
    }
    virtual FAudioDevice* CreateAudioDevice() override
    {
        return new Audio::FMixerDevice(CreateAudioMixerPlatformInterface());
    }
};
IMPLEMENT_MODULE(FPerihelionSoundModule, PPAudioOHOS)

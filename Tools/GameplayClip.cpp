// Local review reel from original, fixed-step Lastwatch test captures.
// WIC decodes our PNGs. Media Foundation writes a silent H.264 stream.
// The second pass checks every frame's size, timing and decoded lightness.
#define NOMINMAX
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <wincodec.h>
#include <wrl.h>
#include <filesystem>
#include <stdexcept>
#include <vector>
#include <string>
#include <cstdio>
#include <iostream>
#include <algorithm>
#include <cmath>
using Microsoft::WRL::ComPtr;
using Path=std::filesystem::path;
using Byte=unsigned char;
template<class T>using Ref=ComPtr<T>;
static void check(HRESULT hr,const char* at){
    if(FAILED(hr)){
        std::fprintf(stderr,"Media error 0x%08lx at %s\n",hr,at);
        throw std::runtime_error("Media operation failed");
    }
}
#define CALL(X) check((X),#X)
static void require(bool good,const char* what) { if(!good) throw std::runtime_error(what); }
struct Video {
    unsigned w=0,h=0,rate=60;
    std::vector<Byte> rgb;
    Ref<IWICImagingFactory> wic;
    Video(){
        CALL(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&wic)));
    }
    void read(const Path& path){
        Ref<IWICBitmapDecoder> source;
        CALL(wic->CreateDecoderFromFilename(path.c_str(),nullptr,GENERIC_READ,WICDecodeMetadataCacheOnDemand,&source));
        Ref<IWICBitmapFrameDecode> frame;
        CALL(source->GetFrame(0,&frame));
        Ref<IWICFormatConverter> decoder;
        CALL(wic->CreateFormatConverter(&decoder));
        CALL(decoder->Initialize(frame.Get(),GUID_WICPixelFormat32bppBGR,WICBitmapDitherTypeNone,
                                 nullptr,0.,WICBitmapPaletteTypeCustom));
        unsigned x=0,y=0;
        CALL(frame->GetSize(&x,&y));
        if(!w){w=x;h=y;rgb.resize(w*h*4);}
        require(x==w && y==h && !(x&1) && !(y&1),"Expect uniform, even dimensions");
        CALL(decoder->CopyPixels(nullptr,w*4,unsigned(rgb.size()),rgb.data()));
    }
    void format(IMFMediaType* fmt,const GUID& codec){
        CALL(fmt->SetGUID(MF_MT_MAJOR_TYPE,MFMediaType_Video));
        CALL(fmt->SetGUID(MF_MT_SUBTYPE,codec));
        CALL(fmt->SetUINT32(MF_MT_INTERLACE_MODE,MFVideoInterlace_Progressive));
        CALL(MFSetAttributeSize(fmt,MF_MT_FRAME_SIZE,w,h));
        CALL(MFSetAttributeRatio(fmt,MF_MT_FRAME_RATE,rate,1));
        CALL(MFSetAttributeRatio(fmt,MF_MT_PIXEL_ASPECT_RATIO,1,1));
        CALL(fmt->SetUINT32(MF_MT_VIDEO_PRIMARIES,MFVideoPrimaries_BT709));
        CALL(fmt->SetUINT32(MF_MT_YUV_MATRIX,MFVideoTransferMatrix_BT709));
        CALL(fmt->SetUINT32(MF_MT_TRANSFER_FUNCTION,MFVideoTransFunc_709));
        CALL(fmt->SetUINT32(MF_MT_VIDEO_NOMINAL_RANGE,MFNominalRange_16_235));
    }
    LONGLONG time(int n)const { return 10000000ll*n/rate; }
    // Rec.709 limited range. Average chroma over each 2x2 cell.
    void convert(Byte* out)const {
        auto uv=out+w*h;
        for(unsigned y=0;y<h;y+=2)for(unsigned x=0;x<w;x+=2) {
            int sr=0,sg=0,sb=0;
            for(unsigned j:{0u,w})for(unsigned i:{0u,1u}) {
                const unsigned k=y*w+x+j+i;
                const int b=rgb[4*k],g=rgb[4*k+1],r=rgb[4*k+2];
                out[k]=Byte(16+((47*r+157*g+16*b+128)>>8));
                sr+=r;sg+=g;sb+=b;
            }
            *uv++=Byte(128+((-26*sr-87*sg+113*sb+512)>>10));
            *uv++=Byte(128+((112*sr-102*sg-10*sb+512)>>10));
        }
    }
    int run(Path folder,int first,int last,Path target,bool gaits){
        require(first>0 && last>=first && last-first<2400,"Invalid sequence");
        require(!std::filesystem::exists(target),"Choose a new output filename");
        auto file=[&](int n){
            wchar_t label[32];
            if(gaits) {
                // WatchGaitFilm records 7 seconds per creature plus three
                // separate 3-second studies of their impact response.
                require(n<=1800,"Unknown gait frame");
                const int i=n-1;
                const int take=i<1260?i/420:3+(i-1260)/180;
                const int frame=i<1260?i%420:(i-1260)%180;
                swprintf_s(label,L"Gait%d-%03d.png",take,frame);
            } else swprintf_s(label,L"Pose%03d.png",n);
            return folder/label;
        };
        for(int n=first;n<=last;n++)require(std::filesystem::exists(file(n)),"Incomplete source");
        read(file(first));
        Ref<IMFSinkWriter> writer;
        CALL(MFCreateSinkWriterFromURL(target.c_str(),nullptr,nullptr,&writer));
        Ref<IMFMediaType> input,output;
        CALL(MFCreateMediaType(&output)); format(output.Get(),MFVideoFormat_H264);
        CALL(output->SetUINT32(MF_MT_AVG_BITRATE,w>1920?50000000:22000000));
        DWORD stream=0;
        CALL(writer->AddStream(output.Get(),&stream));
        CALL(MFCreateMediaType(&input));format(input.Get(),MFVideoFormat_NV12);
        CALL(writer->SetInputMediaType(stream,input.Get(),nullptr));
        CALL(writer->BeginWriting());
        std::vector<std::vector<Byte>> checks;
        for(int n=first;n<=last;n++){
            if(n>first) read(file(n));
            Ref<IMFSample> sample;
            Ref<IMFMediaBuffer> data;
            const unsigned size=w*h*3/2;
            CALL(MFCreateMemoryBuffer(size,&data));
            Byte* at=nullptr;
            CALL(data->Lock(&at,nullptr,nullptr));
            convert(at);
            auto& grid=checks.emplace_back();
            for(unsigned y=8;y<h;y+=24)for(unsigned x=8;x<w;x+=24)grid.push_back(at[y*w+x]);
            CALL(data->Unlock());
            CALL(data->SetCurrentLength(size));
            CALL(MFCreateSample(&sample));
            CALL(sample->AddBuffer(data.Get()));
            CALL(sample->SetSampleTime(time(n-first)));
            CALL(sample->SetSampleDuration(time(n-first+1)-time(n-first)));
            CALL(writer->WriteSample(stream,sample.Get()));
        }
        CALL(writer->Finalize());writer.Reset();
        Ref<IMFSourceReader> verify;
        CALL(MFCreateSourceReaderFromURL(target.c_str(),nullptr,&verify));
        constexpr DWORD idx=static_cast<DWORD>(MF_SOURCE_READER_FIRST_VIDEO_STREAM);
        Ref<IMFMediaType> decode;
        CALL(MFCreateMediaType(&decode));
        CALL(decode->SetGUID(MF_MT_MAJOR_TYPE,MFMediaType_Video));
        CALL(decode->SetGUID(MF_MT_SUBTYPE,MFVideoFormat_NV12));
        CALL(verify->SetCurrentMediaType(idx,nullptr,decode.Get()));
        int count=0;
        double worst=0;
        for(;;){
            DWORD flags=0;
            LONGLONG when=0;
            Ref<IMFSample> sample;
            CALL(verify->ReadSample(idx,0,nullptr,&flags,&when,&sample));
            if(flags&MF_SOURCE_READERF_ENDOFSTREAM)break;
            if(!sample)continue;
            require(count<int(checks.size()) && std::abs(when-time(count))<18000,"Decoded timing mismatch");
            Ref<IMFMediaBuffer> data;
            CALL(sample->ConvertToContiguousBuffer(&data));
            Byte* pixels=nullptr;DWORD size=0;
            CALL(data->Lock(&pixels,nullptr,&size));
            require(size>=w*h*3/2,"Partial decoded frame");
            double diff=0;size_t k=0;
            for(unsigned y=8;y<h;y+=24)for(unsigned x=8;x<w;x+=24)
                diff+=std::abs(int(pixels[y*w+x])-checks[count][k++]);
            worst=std::max(worst,diff/k);
            CALL(data->Unlock());
            ++count;
        }
        std::printf("Decoded %d frames %u x %u @ %u, duration %.4f s, worst frame mean lightness error %.3f\n",
                    count,w,h,rate,double(count)/rate,worst);
        require(count==int(checks.size()) && worst<10,"Verification mismatch");
        return 0;
    }
};
int wmain(int argc,wchar_t** argv){
    if(argc!=5 && !(argc==6 && std::wstring(argv[5])==L"Gaits"))return 2;
    int result=1;
    try{
        CALL(CoInitializeEx(nullptr,COINIT_MULTITHREADED));
        CALL(MFStartup(MF_VERSION));
        result=Video().run(argv[1],_wtoi(argv[2]),_wtoi(argv[3]),argv[4],argc==6);
    }catch(const std::exception& e){std::cerr<<e.what()<<std::endl;}
    MFShutdown();CoUninitialize();
    return result;
}

#include "image_assets.h"
#include <algorithm>
#include <cstdlib>
#include <memory>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#else
// Other platforms decode with the vendored stb_image (third_party/stb/stb_image.SOURCE.json).
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wsign-compare"
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#pragma GCC diagnostic ignored "-Wpedantic"
#endif
#include "../third_party/stb/stb_image.h"
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif
#endif

namespace seraph {
namespace {
#include "monster_image_metadata.inc"
std::size_t pixelCount(int width,int height) {
    if(width<=0 || height<=0 || std::uint64_t(width)*height>16*1024*1024)
        throw Unsupported("Invalid image dimensions or image exceeds native 16M-pixel bound");
    return std::size_t(width)*height;
}
#ifndef _WIN32
// Five converted retail images (mon129_0, mon129_1, mc34_0, mc60_0, efcimg0_0_0) hold a complete
// zlib stream that ends before the last scanline. GDI+ loads them; stb_image refuses. Keep the
// bytes present and leave the remainder transparent black. Only the shape those files have is
// admitted: 8-bit RGBA, not interlaced. Parity with GDI+ on the partial scanline is unverified.
ImagePixels decodeShortPng(const Bytes& b,std::uint32_t w,std::uint32_t h,std::size_t count) {
    const auto fail=[]{return std::runtime_error("PNG decoding failed");};
    if(b.u8(24)!=8 || b.u8(25)!=6 || b.u8(26)!=0 || b.u8(27)!=0 || b.u8(28)!=0) throw fail();
    std::vector<std::uint8_t> packed;
    for(std::size_t at=8;at+12<=b.data.size();) {
        const std::size_t length=b.be32(at);const auto type=b.be32(at+4);
        if(length>b.data.size()-at-12) throw fail();
        if(type==0x49444154) packed.insert(packed.end(),b.data.begin()+std::ptrdiff_t(at+8),b.data.begin()+std::ptrdiff_t(at+8+length));
        if(type==0x49454e44) break;
        at+=12+length;
    }
    int length=0;
    const auto release=[](char* p){stbi_image_free(p);};
    std::unique_ptr<char,decltype(release)> raw(stbi_zlib_decode_malloc_guesssize_headerflag(
        reinterpret_cast<const char*>(packed.data()),int(packed.size()),16384,&length,1),release);
    const std::size_t stride=std::size_t(w)*4,need=(stride+1)*h;
    // A stream of full length that stb_image still rejected is some other fault.
    if(!raw || length<=0 || std::size_t(length)>=need) throw fail();
    std::vector<std::uint8_t> lines(need);
    std::copy(raw.get(),raw.get()+length,lines.begin());
    ImagePixels out{int(w),int(h),std::vector<std::uint8_t>(count*4)};
    for(std::size_t y=0;y<h;++y) {
        const auto filter=lines[y*(stride+1)];const auto* in=&lines[y*(stride+1)+1];
        auto* row=&out.rgba[y*stride];const auto* above=y ? row-stride : nullptr;
        for(std::size_t i=0;i<stride;++i) {
            const int left=i>=4 ? row[i-4] : 0,up=above ? above[i] : 0,corner=above && i>=4 ? above[i-4] : 0;
            int predicted=0;
            if(filter==1) predicted=left;
            else if(filter==2) predicted=up;
            else if(filter==3) predicted=(left+up)/2;
            else if(filter==4) {
                const int p=left+up-corner,pa=std::abs(p-left),pb=std::abs(p-up),pc=std::abs(p-corner);
                predicted=pa<=pb && pa<=pc ? left : pb<=pc ? up : corner;
            }else if(filter!=0) throw fail();
            row[i]=std::uint8_t(in[i]+predicted);
        }
    }
    return out;
}
#endif
int signedLittle(const Bytes& b,std::size_t at) {
    const auto value=int(b.u8(at))+(int(b.u8(at+1))<<8);return value<32768 ? value : value-65536;
}
}
ImagePixels decodePng(const Bytes& b) {
    static constexpr std::array<std::uint8_t,8> signature{137,80,78,71,13,10,26,10};
    b.require(0,33);
    if(!std::equal(signature.begin(),signature.end(),b.data.begin()) || b.be32(8)!=13 || b.be32(12)!=0x49484452)
        throw Unsupported("Image is not a PNG with an IHDR header");
    const auto w=b.be32(16),h=b.be32(20);
    if(w>32767 || h>32767 || b.data.size()>128*1024*1024) throw Unsupported("PNG exceeds native size bound");
    const auto count=pixelCount(int(w),int(h));
#ifdef _WIN32
    struct Runtime {
        ULONG_PTR token=0;
        Runtime() {Gdiplus::GdiplusStartupInput input;if(Gdiplus::GdiplusStartup(&token,&input,nullptr)!=Gdiplus::Ok) throw std::runtime_error("PNG runtime initialization failed");}
        ~Runtime() {Gdiplus::GdiplusShutdown(token);}
    } runtime;
    IStream* raw=nullptr;
    if(FAILED(CreateStreamOnHGlobal(nullptr,TRUE,&raw))) throw std::runtime_error("PNG memory stream failed");
    const auto release=[](IStream* p){p->Release();};std::unique_ptr<IStream,decltype(release)> stream(raw,release);
    ULONG written=0;
    if(FAILED(raw->Write(b.data.data(),ULONG(b.data.size()),&written)) || written!=b.data.size()) throw std::runtime_error("PNG stream write failed");
    LARGE_INTEGER begin{};if(FAILED(raw->Seek(begin,STREAM_SEEK_SET,nullptr))) throw std::runtime_error("PNG stream seek failed");
    Gdiplus::Bitmap bitmap(raw,FALSE);
    if(bitmap.GetLastStatus()!=Gdiplus::Ok || bitmap.GetWidth()!=w || bitmap.GetHeight()!=h) throw std::runtime_error("PNG decoding failed");
    Gdiplus::Rect rect(0,0,int(w),int(h));Gdiplus::BitmapData data{};
    if(bitmap.LockBits(&rect,Gdiplus::ImageLockModeRead,PixelFormat32bppARGB,&data)!=Gdiplus::Ok) throw std::runtime_error("PNG pixel access failed");
    // Allocate before locking would avoid an allocation exception while locked;
    // the guard also covers all other exits from this scope.
    struct Unlock {Gdiplus::Bitmap& bitmap;Gdiplus::BitmapData& data;~Unlock(){bitmap.UnlockBits(&data);}} unlock{bitmap,data};
    ImagePixels out{int(w),int(h),std::vector<std::uint8_t>(count*4)};
    for(unsigned y=0;y<h;++y) {
        const auto* row=static_cast<const std::uint8_t*>(data.Scan0)+std::ptrdiff_t(y)*data.Stride;
        for(unsigned x=0;x<w;++x) {
            const auto at=(std::size_t(y)*w+x)*4;
            out.rgba[at]=row[x*4+2];out.rgba[at+1]=row[x*4+1];out.rgba[at+2]=row[x*4];out.rgba[at+3]=row[x*4+3];
        }
    }
    return out;
#else
    // Straight (non-premultiplied) 8-bit RGBA, the layout the Windows path produces.
    if(b.data.size()>std::size_t(INT32_MAX)) throw Unsupported("PNG exceeds native size bound");
    int dw=0,dh=0,channels=0;
    const auto release=[](stbi_uc* p){stbi_image_free(p);};
    std::unique_ptr<stbi_uc,decltype(release)> decoded(stbi_load_from_memory(b.data.data(),int(b.data.size()),&dw,&dh,&channels,4),release);
    if(!decoded) return decodeShortPng(b,w,h,count);
    if(dw!=int(w) || dh!=int(h)) throw std::runtime_error("PNG decoding failed");
    ImagePixels out{int(w),int(h),std::vector<std::uint8_t>(count*4)};
    std::copy(decoded.get(),decoded.get()+count*4,out.rgba.begin());
    return out;
#endif
}
FieldImage decodeIcpPixels(const Bytes& b,const ImagePixels& embedded) {
    b.require(0,12);
    if(b.u8(0)!='I' || b.u8(1)!='C' || b.u8(2)!='P') throw Unsupported("Not an ICP image");
    FieldImage out;out.logicalSize=std::array<int,2>{signedLittle(b,4),signedLittle(b,6)};out.nearest=(b.u8(3)&1)!=0;
    const auto width=signedLittle(b,8),height=signedLittle(b,10);const auto count=pixelCount(width,height);
    const auto embeddedCount=pixelCount(embedded.width,embedded.height);
    if(embedded.rgba.size()!=embeddedCount*4 || embeddedCount*3<4+1024+count) throw std::runtime_error("Truncated ICP palette/index stream");
    // Android loadTexture supplies ARGB ints. On little-endian ARM, the first
    // pixel's BGRA bytes specify the source-byte permutation for the packed stream.
    const std::array<unsigned,4> bgra{2,1,0,3};std::array<int,4> order{-1,-1,-1,-1};
    for(unsigned i=0;i<4;++i) {
        auto marker=embedded.rgba[bgra[i]];
        if(marker>=128) {if(i!=0) continue;marker=3;}
        if(marker>3) throw Unsupported("ICP channel marker outside original permutation table");
        order[marker]=int(bgra[i]);
    }
    for(unsigned i=0;i<3;++i) if(order[i]<0) throw Unsupported("Incomplete ICP channel permutation");
    auto packed=[&](std::size_t at) {return embedded.rgba[(at/3)*4+std::size_t(order[at%3])];};
    out.pixels={width,height,std::vector<std::uint8_t>(count*4)};
    for(std::size_t i=0;i<count;++i) {
        const auto index=packed(4+1024+i);
        for(unsigned c=0;c<4;++c) out.pixels.rgba[i*4+c]=packed(4+std::size_t(index)*4+c);
    }
    // Preserve all original RGBA entries, including magenta placeholder colors.
    return out;
}
FieldImage decodeFieldImage(const Bytes& b) {
    b.require(0,4);
    if(b.u8(0)=='I' && b.u8(1)=='C' && b.u8(2)=='P') {
        b.require(0,12);Bytes embedded{{b.data.begin()+12,b.data.end()}};
        return decodeIcpPixels(b,decodePng(embedded));
    }
    if(b.u8(0)=='I' && b.u8(1)=='N' && b.u8(2)=='P') {
        FieldImage out;out.pixels=decodePng(Bytes{{b.data.begin()+4,b.data.end()}});
        out.logicalSize=std::array<int,2>{out.pixels.width,out.pixels.height};out.nearest=(b.u8(3)&1)!=0;return out;
    }
    FieldImage out;out.pixels=decodePng(b);return out; // Converted PNG lacks original ICP metadata.
}
namespace {
bool mobilePresentation=false;
}
void setMobileGraphics(bool enabled){mobilePresentation=enabled;}
bool mobileGraphicsEnabled(){return mobilePresentation;}
std::filesystem::path selectGraphicFile(const std::filesystem::path& androidRoot,const std::string& stem) {
    // Never read or write gameplay archives from the Mobile overlay.
    if(mobilePresentation) {
        const auto mobile=androidRoot.parent_path()/"sp_data"/(stem+".png");
        if(std::filesystem::is_regular_file(mobile))return mobile;
    }
    for(const auto* ext:{".dat",".png"}) {
        const auto original=androidRoot/(stem+ext);
        if(std::filesystem::is_regular_file(original))return original;
    }
    return {};
}
FieldImage reloadPresentationImage(const std::filesystem::path& androidRoot,const FieldImage& original) {
    if(original.source.empty())return original;
    const auto selected=selectGraphicFile(androidRoot,original.source.stem().string());
    if(selected.empty())throw std::runtime_error("Missing original presentation image: "+original.source.filename().string());
    auto image=decodeFieldImage(Bytes::load(selected));
    image.source=selected;
    // ICP logical sprite bounds belong to Android's gameplay presentation contract,
    // not to whichever PNG is currently shown. Do not rewrite model geometry.
    if(original.logicalSize && !image.logicalSize)image.logicalSize=original.logicalSize;
    if(original.nearest && !image.nearest)image.nearest=original.nearest;
    return image;
}
FieldImage loadFieldImage(const std::filesystem::path& root,const std::string& prefix,int image,int palette,bool allowMissing) {
    if((prefix!="fldchr" && prefix!="mc" && prefix!="feimg" && prefix!="mon" && prefix!="btlbg" && prefix!="sysimg") || image<0 || palette<0) throw Unsupported("Invalid field image key");
    auto find=[&](int pal) -> std::optional<std::filesystem::path> {
        const auto stem=prefix+std::to_string(image)+"_"+std::to_string(pal);
        auto path=selectGraphicFile(root,stem);if(!path.empty()) return path;
        return std::nullopt;
    };
    auto path=find(palette);if(!path && prefix!="feimg" && prefix!="mon" && prefix!="btlbg") path=find(0);
    if(!path && allowMissing) return {};
    if(!path) throw std::runtime_error("Missing field image and palette-zero fallback: "+prefix+std::to_string(image));
    const auto bytes=Bytes::load(*path);auto out=decodeFieldImage(bytes);out.source=*path;
    if(prefix=="mon" && !out.logicalSize) {
        // A loose PNG on the original padded canvas keeps the original ICP
        // rectangle even when its pixels have changed. An unwrapped image on
        // another canvas supplies its own dimensions, as with INP.
        out.logicalSize=std::array<int,2>{out.pixels.width,out.pixels.height};
        for(const auto& m:monsterImageMetadata)if(m.image==image && m.palette==palette &&
            out.pixels.width==m.storageWidth && out.pixels.height==m.storageHeight) {
            out.logicalSize=std::array<int,2>{m.width,m.height};out.nearest=m.nearest;break;
        }
    }
    return out;
}
}

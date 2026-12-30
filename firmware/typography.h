#pragma once
#include "atlas.h"
#include "roboto.h"
#include <vector>
#include <memory>
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#ifdef ESP_PLATFORM
#include "esp_heap_caps.h"
// The rasterizer allocates a large temporary edge pool per glyph. Keep
// that pool out of the internal heap used by the network and RGB DMA.
#define STBTT_malloc(n,u) heap_caps_malloc((n),heap_caps_get_total_size(MALLOC_CAP_SPIRAM)?MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT:MALLOC_CAP_8BIT)
#define STBTT_free(p,u) heap_caps_free(p)
// Do not abort on a floating-point edge outside the bitmap by a fraction
// of a pixel. The renderer clips the trusted, compiled-in font to its box.
#define STBTT_assert(condition) ((void)0)
#endif
#define STBTT_STATIC
#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"
#undef STB_TRUETYPE_IMPLEMENTATION
#undef STBTT_STATIC
#ifdef ESP_PLATFORM
#undef STBTT_malloc
#undef STBTT_free
#undef STBTT_assert
#endif
#pragma GCC diagnostic pop
#include <algorithm>
#include <array>
#include <string_view>

namespace ud::type {
// The trusted font is compiled in. Only the rasterizer reads its tables.
inline const stbtt_fontinfo &font(){
  static const auto info=[]{
    stbtt_fontinfo f{};
    stbtt_InitFont(&f,roboto,0);
    return f;
  }();
  return info;
}
constexpr int em=2048; // Roboto units per em
inline int glyphIndex(unsigned code){
  static const auto indexes=[]{
    std::array<int,129> ids{};
    for(int i=32;i<=128;++i)
      ids[i]=stbtt_FindGlyphIndex(&font(),i==127?176:i==128?183:i);
    return ids;
  }();
  return indexes[code];
}
inline int advance(unsigned ch,int){
  static const auto widths=[]{
    std::array<int,129> values{};
    for(int i=32;i<=128;++i)
      stbtt_GetGlyphHMetrics(&font(),glyphIndex(i),&values[i],nullptr);
    return values;
  }();
  return widths[ch];
}
struct Glyph {
  int size=0,code=0,x=0,y=0,w=0,h=0;
  #ifdef ESP_PLATFORM
  struct Free {void operator()(uint8_t *p)const{heap_caps_free(p);}};
  std::unique_ptr<uint8_t[],Free> coverage;
  size_t allocated=0;
  #else
  std::vector<uint8_t> coverage;
  #endif
};
inline const Glyph &glyph(int code,int size){
  // Bounded, single-render-thread cache. No allocation per frame for
  // repeated labels, and no dependency on a board's pixel dimensions.
  static std::array<Glyph,48> cache;
  static unsigned next=0;
  for(const auto &g:cache)if(g.code==code && g.size==size)return g;
  auto &g=cache[next++%cache.size()];
  g.code=code;g.size=size;
  const float scale=stbtt_ScaleForMappingEmToPixels(&font(),size);
  int right,bottom;
  const int id=glyphIndex(code);
  stbtt_GetGlyphBitmapBox(&font(),id,scale,scale,&g.x,&g.y,&right,&bottom);
  g.w=right-g.x;g.h=bottom-g.y;
  const size_t bytes=g.w*g.h;
  if(!bytes)return g;
  #ifdef ESP_PLATFORM
  if(bytes>g.allocated){
    g.coverage.reset();
    const auto caps=heap_caps_get_total_size(MALLOC_CAP_SPIRAM)?MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT:MALLOC_CAP_8BIT;
    g.coverage.reset(static_cast<uint8_t*>(heap_caps_malloc(bytes,caps)));
    g.allocated=g.coverage?bytes:0;
    if(!g.coverage){g.w=g.h=g.size=0;return g;}
  }
  auto *data=g.coverage.get();
  #else
  g.coverage.resize(bytes);
  auto *data=g.coverage.data();
  #endif
  stbtt_MakeGlyphBitmap(&font(),data,g.w,g.h,g.w,scale,scale,id);
  return g;
}

inline int baseline(int size){return int(std::round(size*.35f));}
struct Line {
  // The longest HA field is a 128-byte track title. No heap per label.
  unsigned char codes[128+3];
  int length=0;
  explicit Line(std::string_view text){
    for(size_t i=0;i<text.size() && length<128;++i){
      unsigned char ch=text[i];
      if(ch>=32 && ch<127)codes[length++]=ch;
      else if(ch==0xc2 && i+1<text.size() && (text[i+1]=='\xb0'||text[i+1]=='\xb7'))
        codes[length++]=text[++i]=='\xb0'?127:128;
      else if((ch&0xc0)!=0x80)codes[length++]='?';
    }
  }
  int width(int size)const{
    int total=0;
    for(int i=0;i<length;++i)total+=advance(codes[i],size);
    return total*size;
  }
  // Bounds use the same baseline and outward rounding as the rasterizer.
  // Cache font units once. A fit check never renders or evicts glyphs.
  int reach(int dy,int size)const{
    struct Bounds {short low,high;};
    static const auto bounds=[]{
      std::array<Bounds,129> a{};
      for(int ch=32;ch<=128;++ch){
        int low=0,high=0;
        stbtt_GetGlyphBox(&font(),glyphIndex(ch),nullptr,&low,nullptr,&high);
        a[ch]={short(low),short(high)};
      }
      return a;
    }();
    int up=0,down=0;
    for(int i=0;i<length;++i){
      up=std::max(up,int(bounds[codes[i]].high));
      down=std::max(down,-int(bounds[codes[i]].low));
    }
    const int base=dy+baseline(size);
    return std::max((up*size+em-1)/em-base,base+(down*size+em-1)/em);
  }
  // A line can fit even when its advance exceeds the narrowest chord.
  // Test each glyph separately so a descender in the middle of a word
  // does not reduce the usable width at both ends.
  bool fitsDisk(int dy,int size,int radius)const{
    float left=-width(size)/(2.f*em);
    const int base=dy+baseline(size);
    for(int i=0;i<length;++i){
      const auto &g=glyph(codes[i],size);
      const int x=int(std::round(left))+g.x,y=base+g.y;
      const int dx=std::max(std::abs(x),std::abs(x+g.w));
      const int reach=std::max(std::abs(y),std::abs(y+g.h));
      if(g.w && dx*dx+reach*reach>radius*radius)return false;
      left+=float(advance(codes[i],size))*size/em;
    }
    return true;
  }
  // Clip only at glyph boundaries. The dots occupy part of the line budget.
  int clip(int size,int pixels){
    int total=width(size),limit=pixels*em;
    if(total<=limit)return total;
    int dots=3*advance('.',size)*size;
    if(dots>limit){length=0;return 0;}
    while(length && (total+dots>limit || codes[length-1]==' '))
      total-=advance(codes[--length],size)*size;
    for(int i=0;i<3;++i)codes[length++]='.';
    return total+dots;
  }
};

// Use one reference phrase across all menus. It is wider in Roboto than
// Medium with two extra W glyphs. Longer user labels scroll at this size.
inline int wordSize(int preferred,int pixels){
  static const int units=Line("Living Room").width(1);
  return std::min(preferred,std::max(1,pixels*em/units));
}

// A single advance table measures every size. Keep the same baseline
// and size for all choices in a row, even when the label changes.
#ifdef UD_TRACE_TYPE
void traceFit(int preferred,int minimum,int pixels,int widest,int result,const char *text);
#endif
struct Row {
  int preferred,minimum,pixels;
  int widest=0;
#ifdef UD_TRACE_TYPE
  std::string widestText;
#endif
  void include(std::string_view text){
    const int w=Line(text).width(1);
#ifdef UD_TRACE_TYPE
    if(w>widest)widestText=text;
#endif
    widest=std::max(widest,w);
  }
  int size()const{
    int result=preferred;
    if(widest && preferred*widest>pixels*em){
      const int fit=pixels*em/widest;
      result=std::max(minimum,fit);
    }
#ifdef UD_TRACE_TYPE
    if(widest)traceFit(preferred,minimum,pixels,widest,result,widestText.c_str());
#endif
    return result;
  }
};
} // namespace ud::type

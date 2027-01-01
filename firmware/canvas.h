#pragma once
#include <algorithm>
#include <cmath>
#include <cstring>
#include <iterator>
#include <string>
#include <string_view>
#include "dial_ui.h"
#include "typography.h"

namespace ud {
// Draw the whole panel or one horizontal strip. Big-endian RGB565 matches the
// SPI panel and the ST7701S driver's configured RGB bus byte order.
class Canvas {
  int side,first,rows;
  uint16_t *pixels;
  static uint16_t swap(uint16_t c) { return uint16_t((c<<8)|(c>>8)); }
  static uint16_t rgb(unsigned c) { return uint16_t(((c>>8)&0xf800)|((c>>5)&0x7e0)|((c>>3)&31)); }
  void pixel(int x,int y,uint16_t color,int a=255) {
    y-=first;
    if (unsigned(x)>=unsigned(side)||unsigned(y)>=unsigned(rows)||a<=0) return;
    auto &dst=pixels[y*side+x];
    if (a>=255) {dst=swap(color); return;}
    uint16_t bg=swap(dst);
    auto mix=[&](int mask,int shift) {
      const int v=((color&mask)>>shift)*a+((bg&mask)>>shift)*(255-a);
      return ((v+127)/255)<<shift;
    };
    dst=swap(mix(0xf800,11)|mix(0x7e0,5)|mix(31,0));
  }
  void mask(const atlas::Glyph &g,int left,int top,int em,uint16_t color,uint8_t opacity) {
    const auto paint=[&](int x,int y,int coverage){
      pixel(x,y,color,opacity==255?coverage:(coverage*opacity+127)/255);
    };
    const int w=std::max(1,(g.w*em+g.em/2)/g.em), h=std::max(1,(g.h*em+g.em/2)/g.em);
    if(top>=first+rows || top+h<=first)return;
    if (em==g.em) {
      // Native icons and text need no resampling. Preserve both coverage
      // nibbles even when odd-width images straddle two display strips.
      for(int y=std::max(0,first-top);y<std::min(h,first+rows-top);++y){
        for(int x=std::max(0,-left);x<std::min(w,side-left);++x){
          const int i=y*w+x;
          const auto b=atlas::masks[g.offset+i/2];
          if (const int a=(i&1)?b&15:b>>4) paint(left+x,top+y,a*17);
        }
      }
      return;
    }
    auto alpha=[&](int x,int y) {
      int i=std::min(y,g.h-1)*g.w+std::min(x,g.w-1);
      int b=atlas::masks[g.offset+i/2];
      return (i&1 ? b&15 : b>>4)*17;
    };
    // Integrate the source footprint when reducing a glyph. Sampling a
    // single point can drop a thin edge or make curved digits look jagged.
    if(em<g.em){
      for(int y=std::max(0,first-top);y<std::min(h,first+rows-top);++y){
        const int topEdge=y*g.h, bottomEdge=topEdge+g.h;
        for(int x=std::max(0,-left);x<std::min(w,side-left);++x){
          const int leftEdge=x*g.w, rightEdge=leftEdge+g.w;
          int total=0;
          for(int v=topEdge/h;v*h<bottomEdge;++v){
            const int dy=std::min(bottomEdge,(v+1)*h)-std::max(topEdge,v*h);
            for(int u=leftEdge/w;u*w<rightEdge;++u){
              const int dx=std::min(rightEdge,(u+1)*w)-std::max(leftEdge,u*w);
              total+=alpha(u,v)*dx*dy;
            }
          }
          paint(left+x,top+y,(total+g.w*g.h/2)/(g.w*g.h));
        }
      }
      return;
    }
    for(int y=std::max(0,first-top);y<std::min(h,first+rows-top);++y){
      int sy=std::max(0,((2*y+1)*g.h*128)/h-128);
      int ty=sy&255, v=sy>>8;
      for(int x=0;x<w;++x){
        int sx=std::max(0,((2*x+1)*g.w*128)/w-128);
        int tx=sx&255,u=sx>>8;
        int a=alpha(u,v)*(256-tx)+alpha(u+1,v)*tx;
        int b=alpha(u,v+1)*(256-tx)+alpha(u+1,v+1)*tx;
        paint(left+x,top+y,(a*(256-ty)+b*ty+32768)>>16);
      }
    }
  }
 public:
  Canvas(int width,uint16_t *buffer,int y=0,int height=0):
      side(width),first(y),rows(height?height:width),pixels(buffer) {}
  // The source is already in panel byte order. Sample only the chord of
  // each visible row, using the same center and edge coverage as circle().
  void cover(const uint16_t *image,int width,int radius,bool shadeTitle){
    if(!image || width<=0 || radius<=0)return;
    const int mid=side/2,diameter=2*radius+1;
    const float outer=radius+.5f;
    const int fade=radius*radius/4;
    for(int y=std::max(first,mid-radius);y<std::min(first+rows,mid+radius+1);++y){
      const int dy=y-mid,reach=int(std::sqrt(outer*outer-dy*dy));
      const auto *row=image+((dy+radius)*width/diameter)*width;
      for(int dx=-reach;dx<=reach;++dx){
        const int d2=dx*dx+dy*dy;
        const auto src=row[(dx+radius)*width/diameter];
        // Darken only the outer band under white lettering on bright covers.
        auto color=swap(src);
        if(shadeTitle && fade && d2>fade){
          const unsigned light=256-std::min(144,(d2-fade)*96/fade);
          color=(((color&0xf800)*light>>8)&0xf800) | (((color&0x07e0)*light>>8)&0x07e0) |
                ((color&31)*light>>8);
        }
        const int alpha=d2<=radius*(radius-1)?255:int(255*(outer-std::sqrt(float(d2))));
        pixel(mid+dx,y,color,alpha);
      }
    }
  }
  void snapshot(const uint16_t *rgb565,bool entrance,int top){
    // The camera strip is 480 × 270. Entrance uses the same frame with
    // a centered square crop, matching the original full-screen view.
    const int height=entrance?side:(side*9+8)/16;
    const int width=entrance?270:480, left=(480-width)/2;
    for(int y=std::max(first,top);y<std::min(first+rows,top+height);++y){
      const auto *line=rgb565+480*((y-top)*270/height);
      for(int x=0;x<side;++x)pixel(x,y,line[left+x*width/side]);
    }
  }
  void fill(unsigned color) { std::fill_n(pixels,side*rows,swap(rgb(color))); }
  // Reuse the opaque part of an unchanged button. The antialiased
  // perimeter must be redrawn against the destination's new field.
  bool copyButtonInterior(const uint16_t *previous,int x,int y,float radius,int iconSize){
    const int half=iconSize/2, reach=iconSize-half;
    if(!previous || first || rows!=side || 2*reach*reach>(radius-1)*(radius-1))return false;
    for(int row=y-half;row<y-half+iconSize;++row){
      const int start=row*side+x-half;
      std::memcpy(pixels+start,previous+start,iconSize*sizeof(uint16_t));
    }
    return true;
  }
  void capsule(int x,int y,int half,int radius,unsigned color) {
    circle(x-half,y,radius,color);
    circle(x+half,y,radius,color);
    const int left=std::clamp(x-half,0,side),right=std::clamp(x+half,0,side);
    const auto c=swap(rgb(color));
    for(int row=std::max(first,y-radius+1);row<std::min(first+rows,y+radius);++row)
      std::fill(pixels+(row-first)*side+left,pixels+(row-first)*side+right,c);
  }
  void circle(int cx,int cy,float r,unsigned color) {
    const uint16_t c=rgb(color);
    if (r<=0) return;
    for(int dy=std::max(-int(r),first-cy);dy<std::min(int(r)+1,first+rows-cy);++dy) {
      int y=cy+dy;
      int row=y-first;
      const float reach=std::sqrt((r+0.5f)*(r+0.5f)-dy*dy);
      const int dx=int(reach);
      const int edge=int(std::sqrt(std::max(0.f,(r-0.5f)*(r-0.5f)-dy*dy)));
      int x0=std::clamp(cx-edge+1,0,side), x1=std::clamp(cx+edge,0,side);
      if(x1>x0) std::fill(pixels+row*side+x0,pixels+row*side+x1,swap(c));
      // The radial distance gives the same edge coverage at the top,
      // sides and diagonals. Only the thin perimeter needs blending.
      for(int x=edge;x<=dx;++x){
        const int a=int(255*(r+0.5f-std::sqrt(float(x*x+dy*dy))));
        pixel(cx-x,y,c,a);
        if(x)pixel(cx+x,y,c,a);
      }
    }
  }
  void arc(int cx,int cy,float r,float start,float end,int width,unsigned color) {
    // Walk only pixels in the annulus. Use dot products to clip to the sector.
    const float k=0.01745329252f, half=width/2.f;
    float mid=(start+end)*.5f*k, ax=std::sin(mid),ay=-std::cos(mid);
    float limit=std::cos((end-start)*.5f*k);
    // The display clips the outside of the screen arc. Cover every
    // boundary pixel, antialiasing only its inner edge.
    const bool rim=cx==side/2 && cy==side/2 && r+half==side*.5f;
    const int outer=int(r+half+(rim?2:1)),inner=std::max(int(r-half-1),0);
    for(int y=std::max(-outer,first-cy);y<std::min(outer+1,first+rows-cy);++y){
      int edge=int(std::sqrt(float(outer*outer-y*y)));
      int skip=int(std::sqrt(float(std::max(0,inner*inner-y*y))));
      for(int x=-edge;x<=edge;++x) {
        if(x<0 && x>-skip) x=skip;
        if(rim){
          const float u=x+.5f,v=y+.5f,d=std::sqrt(u*u+v*v);
          if(d<=r+half+.71f && ax*u+ay*v>=limit*d)
            pixel(cx+x,cy+y,rgb(color),int(255*(d-r+half+.5f)));
          continue;
        }
        float dist=std::sqrt(float(x*x+y*y));
        if(ax*x+ay*y>=limit*dist)
          pixel(cx+x,cy+y,rgb(color),int(255*(half+.5f-std::abs(dist-r))));
      }
    }
    for(float a:{start*k,end*k}){
      const auto [dx,dy]=dial_ui::arcOffset(r,a,width);
      circle(cx+dx,cy+dy,width/2,color);
    }
  }
  static const atlas::Glyph *iconMask(std::string_view key,int size) {
    const auto end=std::end(atlas::glyphs);
    auto g=std::lower_bound(atlas::glyphs+atlas::firstIcon,end,key,
        [](const auto &a,std::string_view name){return std::string_view(a.id)<name;});
    if(g==end||key!=g->id)return nullptr;
    // A new board can still draw until its exact sizes are generated.
    while(g->em<size && g+1!=end && key==g[1].id)++g;
    return g;
  }
  void weatherIcon(int x,int y,std::string_view key,int size,unsigned fallback,uint8_t opacity=255) {
    bool found=false;
    for(const auto &layer:atlas::skyLayers){
      if(key!=layer.condition){
        if(found)break;
        continue;
      }
      const auto *g=iconMask(layer.mask,size);
      if(!g)break;
      mask(*g,x-size/2,y-size/2,size,rgb(layer.color),opacity);
      found=true;
    }
    // A missing shortcut layer must not re-enter the shortcut painter.
    if(!found)icon(x,y,key=="weather-focus"?"partlycloudy":key,size,fallback,opacity);
  }
  void icon(int x,int y,std::string_view key,int size,unsigned color,uint8_t opacity=255) {
    // Only the default shortcut uses the two-tone palette.
    if(key=="weather-focus" || (key=="weather" && color==dial_ui::theme::weather)){
      weatherIcon(x,y,key=="weather"?"partlycloudy":"weather-focus",size,color,opacity);
      return;
    }
    if((key=="eye" || key=="eye-off") && size>0){
      const int left=x-size/2,top=y-size/2;
      for(int j=std::max(0,first-top);j<std::min(size,first+rows-top);++j){
        for(int i=0;i<size;++i){
          int coverage=0;
          for(int dy:{1,3})for(int dx:{1,3}){
            const float u=(4*i+dx)*.5f/size-1.f,v=(4*j+dy)*.5f/size-1.f;
            const float curve=std::abs(v)+.56f*u*u;
            const float slash=std::abs(u-v);
            bool ink=(curve<=.56f && curve>=.40f) || u*u+v*v<.065f;
            if(key=="eye-off" && slash<.26f)ink=slash<.115f && std::abs(u+v)<1.42f;
            coverage+=ink;
          }
          if(coverage)pixel(left+i,top+j,rgb(color),coverage*opacity/4);
        }
      }
      return;
    }
    if(key.size()==257 && key.front()=='@' && size>0){
      const int top=y-size/2,left=x-size/2;
      const auto sample=[&](int u,int v){
        const int bit=std::clamp(v,0,31)*32+std::clamp(u,0,31);
        const char c=key[1+bit/4];
        const int bits=c>='a'?c-'a'+10:c-'0';
        return (bits>>(3-bit%4))&1;
      };
      for(int j=std::max(0,first-top);j<std::min(size,first+rows-top);++j){
        for(int i=0;i<size;++i){
          int coverage=0;
          for(int dy:{1,3})for(int dx:{1,3})
            coverage+=sample((4*i+dx)*8/size,(4*j+dy)*8/size);
          if(coverage)pixel(left+i,top+j,rgb(color),coverage*opacity/4);
        }
      }
      return;
    }
    if(const auto *g=iconMask(key,size))mask(*g,x-size/2,y-size/2,size,rgb(color),opacity);
  }
  // Use the same native Roboto glyphs as straight labels. The sweep
  // limits the title to the available arc, centered at twelve o'clock.
  static int arcLength(int radius,int sweep){
    return int(radius*sweep*3.14159265f/90.f);
  }
  void curvedTitle(const std::string &s,int radius,int size,int sweep,unsigned color,int offset=-1){
    type::Line line(s);
    const int span=arcLength(radius,sweep);
    const float edge=sweep*3.14159265f/180.f;
    const float edgeSin=std::sin(edge),edgeCos=std::cos(edge);
    const int mid=side/2;
    float position=offset<0?-line.clip(size,span)/(2.f*type::em):-span*.5f-offset;
    for(int i=0;i<line.length;++i){
      const auto code=line.codes[i];
      const float advance=float(type::advance(code,size))*size/type::em;
      // Skip hidden letters before rotating, so long titles never wrap
      // around the circle and reappear on the opposite side.
      if(position>=span*.5f)break;
      const float angle=(position+advance/2)/radius;
      position+=advance;
      if(position<=-span*.5f)continue;
      const auto &g=type::glyph(code,size);
      const float cs=std::cos(angle),sn=std::sin(angle);
      const float x=mid+radius*sn,y=mid-radius*cs;
      const int extent=std::max(size,g.w+g.h);
      // Include the preceding row's one-pixel drop shadow on strip displays.
      for(int yy=std::max(first-1,int(y)-extent);yy<std::min(first+rows,int(y)+extent+1);++yy){
        for(int xx=std::max(0,int(x)-extent);xx<std::min(side,int(x)+extent+1);++xx){
          if(offset>=0 && (mid-yy)*edgeSin<std::abs(xx-mid)*edgeCos)continue;
          const float dx=xx-x,dy=yy-y;
          const float u=dx*cs+dy*sn+advance/2-g.x,v=dy*cs-dx*sn-size*.35f-g.y;
          const int a=int(std::floor(u)),b=int(std::floor(v));
          if(a<-1 || b<-1 || a>=g.w || b>=g.h)continue;
          const auto sample=[&](int col,int row){
            return col<0 || row<0 || col>=g.w || row>=g.h?0:g.coverage[row*g.w+col];
          };
          const float f=u-a,k=v-b;
          const int alpha=int((1-k)*((1-f)*sample(a,b)+f*sample(a+1,b))+
                              k*((1-f)*sample(a,b+1)+f*sample(a+1,b+1))+.5f);
          if(alpha){
            pixel(xx,yy+1,rgb(0),alpha/2);
            pixel(xx,yy,rgb(color),alpha);
          }
        }
      }
    }
  }
  void text(int x,int y,const std::string &s,int size,unsigned color,int maxWidth) {
    if(s.empty()||maxWidth<1||y-size>=first+rows||y+size<first) return;
    type::Line line(s);
    const int width=line.clip(size,maxWidth);
    drawLine(line,x-width/(2.f*type::em),y,size,color,0,side);
  }
  void clockDigits(int x,int y,const std::string &s,int size,unsigned color) {
    const type::Line line(s);
    // Roboto's default spacing leaves extra space around the colon.
    // Keep the original dial's compact time width at native resolution.
    const float tracking=-size*0.055f;
    const float width=line.width(size)/float(type::em)+tracking*(line.length-1);
    drawLine(line,x-width/2,y,size,color,0,side,tracking,true);
  }
  void scrollingText(int x,int y,const std::string &s,int size,unsigned color,int maxWidth,int offset){
    const int left=x-maxWidth/2;
    drawLine(type::Line(s),left-offset,y,size,color,left,left+maxWidth);
  }
 private:
  void drawLine(const type::Line &line,float left,int y,int size,unsigned color,int clipLeft,int clipRight,float tracking=0,bool clock=false){
    // Align the left edge of the hour to the same margin as a round
    // digit. Leave the colon and minute columns fixed as the time ticks.
    const int leftBearing=clock?type::glyph('0',size).x:0;
    for(int i=0;i<line.length;++i){
      if(left>clipRight)break;
      const float advance=float(type::advance(line.codes[i],size))*size/type::em;
      if(left+advance<clipLeft){left+=advance+tracking;continue;}
      const auto &g=type::glyph(line.codes[i],size);
      const int x0=int(std::round(left))+(clock && !i?leftBearing:g.x);
      // The clock is a row of tabular digits. Center its separator on the
      // same axis instead of leaving both dots down at the text baseline.
      const int y0=clock ? y-g.h/2 : y+type::baseline(size)+g.y;
      for(int row=std::max(0,first-y0);row<std::min(g.h,first+rows-y0);++row)
        for(int col=std::max(0,clipLeft-x0);col<std::min(g.w,clipRight-x0);++col)
          pixel(x0+col,y0+row,rgb(color),g.coverage[row*g.w+col]);
      left+=advance+tracking;
    }
  }
};
}

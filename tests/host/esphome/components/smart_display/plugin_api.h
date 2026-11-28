// Host double for the small portion of Tessera used by the tile.
#pragma once
#include <ArduinoJson.h>
#include <deque>
#include <functional>
#include <string>
#include <ctime>
struct lv_obj_t { std::string text; int x=0,y=0,w=0,h=0; bool hidden=false; int tone=0; lv_obj_t *parent=nullptr; };
inline std::deque<lv_obj_t> objects;
constexpr int LV_OBJ_FLAG_HIDDEN=1;
inline void lv_obj_set_width(lv_obj_t *o,int w){o->w=w;}
inline void lv_obj_set_y(lv_obj_t *o,int y){o->y=y;}
inline void lv_obj_set_size(lv_obj_t *o,int w,int h){o->w=w;o->h=h;}
inline void lv_obj_set_pos(lv_obj_t *o,int x,int y){o->x=x;o->y=y;}
inline void lv_obj_clear_flag(lv_obj_t *o,int){o->hidden=false;}
inline void lv_obj_add_flag(lv_obj_t *o,int){o->hidden=true;}
namespace theme { enum Role {INK,MUTED,ACCENT,CARD,ON_ACCENT}; }
namespace tessera {
using Text=std::string;
enum class Font {VALUE,HEADLINE,TITLE,BODY};
enum class Tone {NORMAL,GOOD,BUSY,ALERT};
struct TileContext {lv_obj_t *parent;int width,height;uint8_t columns,rows;const char *name;JsonObjectConst options;};
struct Tile {virtual ~Tile()=default; virtual void create(const TileContext&)=0; virtual void on_tick(uint32_t)=0; virtual void on_tap(){} virtual void on_theme()=0;};
struct Plugin {
  virtual void on_message(JsonObjectConst)=0;
  std::function<Tile*()> make;
  void add_tile(const char*,std::function<Tile*()> f){make=f;}
  const char *text(const char *k) const{return k;}
};
inline uint32_t clock_value=0, serial=0;
inline JsonDocument request;
inline uint32_t send(Plugin*,JsonObjectConst r){ request.set(r); return ++serial; }
inline uint32_t epoch(){return clock_value;}
struct LocalTime{int year,month,day;};
inline LocalTime local_time(time_t t){auto d=*localtime(&t);return {1900+d.tm_year,1+d.tm_mon,d.tm_mday};}
inline int days_from_today(time_t t){
  auto day=[](time_t n){auto d=*localtime(&n);d.tm_hour=d.tm_min=d.tm_sec=0;return timegm(&d)/86400;};
  return int(day(t)-day(clock_value));
}
namespace ui {
inline int px(int n){return n;}
inline int line_height(Font f){return f==Font::VALUE?32:16;}
inline int text_width(const std::string &s,Font f){return int(s.size())*line_height(f)/2;}
inline lv_obj_t *label(lv_obj_t*,Font,theme::Role){return &objects.emplace_back();}
inline lv_obj_t *block(lv_obj_t*,theme::Role){return &objects.emplace_back();}
inline void set_color(lv_obj_t*,theme::Role){}
inline void set_fill(lv_obj_t *o,Tone tone,theme::Role){o->tone=static_cast<int>(tone);}
inline void set_text(lv_obj_t *o,const std::string &s){o->text=s;}
inline void set_font(lv_obj_t*,Font){}
}
}
struct lv_point_precise_t {int x=0,y=0;};
inline lv_obj_t *lv_line_create(lv_obj_t*){return &objects.emplace_back();}
inline void lv_line_set_points(lv_obj_t*,lv_point_precise_t*,int){}
inline void lv_obj_set_style_line_color(lv_obj_t*,int,int){}
inline void lv_obj_set_style_line_width(lv_obj_t*,int,int){}
inline void lv_obj_set_style_text_align(lv_obj_t*,int,int){}
constexpr int LV_TEXT_ALIGN_CENTER=0, LV_OBJ_FLAG_CLICKABLE=2;
namespace tessera { inline lv_point_precise_t tap_point(){return {0,0};} }
namespace tessera::ui { inline int tone_color(Tone,theme::Role){return 0;} }

constexpr int LV_PART_MAIN=0;
struct lv_color_t { uint8_t red, green, blue; };
namespace tessera::ui {
inline lv_color_t color(theme::Role role){return role == theme::INK ? lv_color_t{27,27,27} : lv_color_t{255,255,255};}
}
inline lv_color_t lv_obj_get_style_bg_color(lv_obj_t*,int){return {0,159,227};}

inline lv_obj_t *lv_obj_get_parent(lv_obj_t *o){return o->parent;}
inline void lv_obj_set_parent(lv_obj_t *o,lv_obj_t *p){o->parent=p;}
inline void lv_obj_set_style_pad_all(lv_obj_t*,int,int){}

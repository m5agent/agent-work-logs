#include <cassert>
#include <cstdio>
#include "main/hal/papercolor_interval.h"
#include "main/hal/papercolor_rotation.h"
#include "main/apps/app_manager/max_gesture.h"
using namespace papercolor;
int main(){
  WakeDateTime out{};
  assert(add_minutes_to_datetime(2026,12,31,23,30,0,60,&out));
  assert(out.year==2027 && out.month==1 && out.day==1 && out.hour==0 && out.minute==30);
  assert(add_minutes_to_datetime(2024,2,28,23,0,59,1440,&out));
  assert(out.year==2024 && out.month==2 && out.day==29 && out.hour==23 && out.minute==0);
  WakeDateTime anchor{2026,12,30,10,0,0}, now{2026,12,30,10,0,50}, next{};
  int skipped=0;
  assert(next_wake_after_anchor(anchor,60,now,10,&next,&skipped));
  assert(skipped==1 && next.hour==11 && next.minute==0);
  assert(clamp_rotation_for_model(3,false)==1);
  assert(clamp_rotation_for_model(3,true)==3);
  assert(rotation_is_portrait(1) && rotation_is_portrait(3) && !rotation_is_portrait(0) && !rotation_is_portrait(2));
  max_gesture::StateMachine sm; sm.reset();
  auto e=sm.update(1000,true,false); assert(e.count==0);
  e=sm.update(1040,true,false); assert(e.count==0);
  e=sm.update(1100,false,false); assert(e.count==0);
  e=sm.update(1140,false,false); assert(e.count==1 && e.items[0].type==max_gesture::EventType::ShortTone);
  e=sm.update(1450,false,false); assert(e.count==1 && e.items[0].type==max_gesture::EventType::Prev);
  printf("host helper checks PASS\n");
}

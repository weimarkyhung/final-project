#include <cassert>
#include <iostream>
#include "../game.cpp"
int main(){
  assert(game_valid(403,335)==1);
  assert(game_valid(380,510)==0);
  game_start();
  assert(game_plant(403,335)==1);
  assert(game_count()==10);assert(game_total_planted()==10);
  assert(game_plant(700,350)==0);
  // First 20 seconds: absolutely no loss.
  game_tick(20.0);assert(game_count()==10);assert(game_total_dropped()==0);
  assert(game_required_clicks()==4);
  game_tick(1.0);assert(game_count()==0);assert(game_total_dropped()==10); // Can't drop below zero.
  assert(game_event_loss()==10);
  game_reset();game_start();
  for(int i=0;i<100;i++)assert(game_plant(403,335)==1);
  assert(game_count()==1000);
  game_tick(20.0);assert(game_count()==1000);
  game_tick(1.0); assert(game_count()==970); // 20–21: fewer than 4 clicks, -30.
  for(int i=0;i<4;i++)assert(game_plant(403,335)==1);
  game_tick(1.0);assert(game_count()==1010); // 21–22: four clicks, safe.
  game_tick(18.0); assert(game_required_clicks()==5); // elapsed 40
  assert(game_count()<=1010); // Subsequent empty windows may have penalties.
  const int before=game_count();
  for(int i=0;i<4;i++)game_plant(403,335);
  game_tick(1.0);assert(game_count()==before+10); // 4 clicks = +40, then -30.
  game_tick(9.0);assert(game_required_clicks()==6); // elapsed 50
  const int pre=game_count();
  for(int i=0;i<5;i++)game_plant(403,335);
  game_tick(1.0);assert(game_count()==pre+20); // 5 clicks = +50, -30.
  for(int i=0;i<6;i++)game_plant(403,335);
  const int safe=game_count();game_tick(1.0);assert(game_count()==safe);
  game_tick(8.0); assert(game_status()==2);
  assert(game_plant(403,335)==0);
  assert(game_total_planted()-game_total_dropped()==game_count());
  std::cout<<"PASS: +10/click; 0-20 safe; 4/5/6 clicks/s; -30 per failed second; final score\n";
}

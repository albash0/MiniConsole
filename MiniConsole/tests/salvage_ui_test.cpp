#include "../MiniConsole.ino"
#include <cassert>
static void tap(Key key,bool held=false){for(auto &b:buttons)b=Button{};buttons[key].pressed=buttons[key].repeated=true;buttons[key].held=held;buttons[key].heldAt=clockNow+=25;handleInput(clockNow);}
int main(){
 using SalvageDive::Phase;using namespace SalvageApp;auto &match=SalvageApp::game;
 Preferences::flash.clear();setup();menuItem=SALVAGE;render(clockNow);tap(A);assert(choosing&&!wireless);
 tap(DOWN);assert(row==1);for(int i=0;i<9;++i)tap(RIGHT);assert(seats==5);for(int i=0;i<9;++i)tap(LEFT);assert(seats==2);
 render(clockNow);tap(A);assert(!choosing&&match.phase==Phase::Handoff&&match.players==2);tap(A);assert(match.phase==Phase::Playing&&!saveCheckpoint(clockNow));
 match.deck[0]=4;match.deck[1]=2;tap(A);tap(A);assert(match.pot==6);render(clockNow);
 tap(B,true);assert(staying&&match.phase==Phase::Playing);buttons[B]=Button{};handleInput(clockNow+=60);assert(!staying&&match.phase==Phase::Banked&&match.scores[0]==6);
 tap(A);assert(match.phase==Phase::Handoff&&match.player==1);tap(A);tap(B,true);buttons[B].pressed=false;handleInput(clockNow+=EXIT_HOLD_MS);assert(screen==HOME&&!staying);
 tap(A);tap(RIGHT);assert(wireless);render(clockNow);tap(A);assert(!choosing&&BattleRadio::running&&network.link.host);render(clockNow);
 uint8_t hm[]={1,2,3,4,5,6},gm[]={2,3,4,5,6,7},data[SalvageLink::PACKET_SIZE];
 SalvageLink::Session join;join.open(false,44,"Console 2",clockNow);network.write(data);assert(join.receive(hm,data,sizeof(data),clockNow));join.write(data);assert(network.receive(gm,data,sizeof(data),clockNow));network.write(data);assert(join.receive(hm,data,sizeof(data),clockNow));join.link.action(clockNow);join.write(data);assert(network.receive(gm,data,sizeof(data),clockNow));tap(A);assert(network.link.phase==ConsoleRoom::Countdown);
 clockNow+=3001;join.write(data);network.receive(gm,data,sizeof(data),clockNow);service(clockNow);assert(network.link.phase==ConsoleRoom::Playing);render(clockNow);
 network.game.deck[0]=3;tap(A);service(clockNow);assert(match.pot==3);render(clockNow);
 tap(B,true);buttons[B].pressed=false;handleInput(clockNow+=EXIT_HOLD_MS);assert(network.link.leaving);service(clockNow+=401);assert(screen==HOME&&!BattleRadio::running);
 puts("Card UI: local handoffs, card art, tap/hold B, wireless setup, named lobby, ready/start, input and graceful exit passed.");
}

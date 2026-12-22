#include "Player.h"
#include "PlayerStrategies.h"
#include "Map.h"
#include "Orders.h"
#include <algorithm>
#include <initializer_list>
#include <iostream>
using namespace Warzone;
namespace {
int failures=0;
void check(bool ok,const char* name){std::cout<<(ok?"PASS: ":"FAIL: ")<<name<<'\n'; if(!ok) ++failures;}
void connect(Territory& t,std::initializer_list<Territory*> n){t.territoryBordersCount=static_cast<int>(n.size());t.territoryBordersArray=new Territory*[n.size()];std::copy(n.begin(),n.end(),t.territoryBordersArray);}
void own(Player& p,Territory& t){t.territoryUpdatePlayer(&p);p.addTerritory(&t);}
bool owns(Player& p,Territory& t){auto v=p.getTerritories();return std::find(v.begin(),v.end(),&t)!=v.end();}
struct Board {
 Player b{"Benevolent"},c{"Cheater"}; Territory a,x,y,z;
 Board(){a.territoryName="A";x.territoryName="B";y.territoryName="C";z.territoryName="D";
 a.territoryTroopsCount=10;x.territoryTroopsCount=1;y.territoryTroopsCount=0;z.territoryTroopsCount=2;
 own(b,a);own(b,x);own(b,y);own(c,z);
 connect(a,{&x});connect(x,{&a,&y});connect(y,{&x,&z});connect(z,{&y});
 b.setStrategy(new BenevolentPlayerStrategy());c.setStrategy(new CheaterPlayerStrategy());}
 int troops(){return a.territoryTroopsCount+x.territoryTroopsCount+y.territoryTroopsCount;}
};
bool issueAll(Player& p,bool& deployFirst){for(int i=0;i<200;++i){int pool=p.getReinforcementPool();auto* orders=p.getOrdersList();int before=orders->size();if(!p.issueOrder())return true;if(orders->size()!=before+1)return false;if(pool>0 && !dynamic_cast<Deploy*>(orders->getOrder(before)))deployFirst=false;}return false;}
bool executeAll(Player& p){auto* list=p.getOrdersList();bool ok=true;while(list->size()){auto* o=list->getOrder(0);o->execute();ok=ok&&o->wasExecuted();list->remove(0);}return ok;}
}
int main(){
 {Board f;f.b.setReinforcementPool(3);bool first=true;int initial=f.troops();bool stopped=issueAll(f.b,first);check(stopped,"Benevolent finishes issuing");check(first&&f.b.getReinforcementPool()==0,"All Deploys issued before Advance");check(f.troops()==initial,"No army changes during issuing");bool advance=false;for(int i=0;i<f.b.getOrdersList()->size();++i)advance|=dynamic_cast<Advance*>(f.b.getOrdersList()->getOrder(i))!=nullptr;check(advance,"Friendly Advance queued");check(executeAll(f.b)&&f.troops()==initial+3,"Orders execute and conserve armies");f.b.setReinforcementPool(3);first=true;check(issueAll(f.b,first)&&first&&f.b.getReinforcementPool()==0&&executeAll(f.b)&&f.troops()==initial+6,"Second turn works");}
 {Board f;f.b.setReinforcementPool(5);check(f.b.issueOrder()&&f.b.getReinforcementPool()>0,"Pending deployment with reinforcements left");check(!f.c.issueOrder()&&f.y.territoryPlayer==&f.c&&owns(f.c,f.y)&&!owns(f.b,f.y)&&f.c.hasConqueredThisTurn(),"Cheater synchronizes ownership and marks conquest");check(f.x.territoryPlayer==&f.b,"Cheater does not capture next layer");bool first=true;check(issueAll(f.b,first)&&first&&f.b.getReinforcementPool()==0,"Benevolent continues after losing planned target");}
 {Player p("Empty");p.setStrategy(new BenevolentPlayerStrategy());check(!p.issueOrder(),"Empty territory list handled");}
 std::cout<<"Failures: "<<failures<<'\n';return failures?1:0;
}

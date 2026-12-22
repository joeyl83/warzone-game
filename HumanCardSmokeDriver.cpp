// Separate C++17 driver: tests all five Human card choices through Card::play().
#include "Player.h"
#include "PlayerStrategies.h"
#include "Map.h"
#include "Cards.h"
#include "Orders.h"
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
using namespace Warzone;

namespace {
bool check(bool ok, const std::string& msg) {
    std::cout << (ok ? "PASS: " : "FAIL: ") << msg << '\n';
    return ok;
}
class ScriptedInput {
    std::istringstream source;
    std::streambuf* old;
public:
    explicit ScriptedInput(const std::string& input)
        : source(input), old(std::cin.rdbuf(source.rdbuf())) { std::cin.clear(); }
    ~ScriptedInput() { std::cin.rdbuf(old); std::cin.clear(); }
    ScriptedInput(const ScriptedInput&) = delete;
    ScriptedInput& operator=(const ScriptedInput&) = delete;
};
int cardIndex(Hand* hand, const std::string& type) {
    for (int i=0; i<hand->size(); ++i) {
        Card* c = hand->getCard(i);
        if (c && c->getType() == type) return i;
    }
    return -1;
}
bool correctOrder(const std::string& type, Order* order) {
    if (type=="bomb") return dynamic_cast<Bomb*>(order)!=nullptr;
    if (type=="blockade") return dynamic_cast<Blockade*>(order)!=nullptr;
    if (type=="airlift") return dynamic_cast<Airlift*>(order)!=nullptr;
    if (type=="diplomacy") return dynamic_cast<Negotiate*>(order)!=nullptr;
    return false;
}
}
int main() {
    // Deck outlives Player and owns cards returned by Card::play().
    Deck deck(5); // One of each card type (draw order may be random).
    Map map;
    Player human("Joshua"), opponent("Opponent");
    human.setStrategy(new HumanPlayerStrategy());
    human.setDeck(&deck);
    if (!check(map.mapLoader("maps/valid.map") && map.validate(),
               "Map loads")) return 1;
    std::vector<Player*> players{&human,&opponent};
    map.distributeMap(players);
    if (!check(human.getTerritories().size()>=2 && !human.toAttack().empty(),
               "Human has two territories and an adjacent enemy")) return 1;
    for (Territory* t : human.getTerritories()) {
        if (t && t->territoryPlayer==&human) t->territoryTroopsCount=10;
    }
    for (int i=0;i<5;++i) deck.draw(human.getHand());
    if (!check(human.getHand()->size()==5,"Hand contains five cards")) return 1;
    human.setReinforcementPool(0);
    human.resetIssuingState();

    for (const std::string type : {"bomb","blockade","airlift","diplomacy","reinforcement"}) {
        int index=cardIndex(human.getHand(),type);
        if (!check(index>=0,"Found card: "+type)) return 1;
        int beforeOrders=human.getOrdersList()->size();
        int beforeCards=human.getHand()->size();
        int beforePool=human.getReinforcementPool();
        std::string answer="2\n"+std::to_string(index+1)+"\n";
        if (type=="bomb" || type=="blockade" || type=="diplomacy") answer+="1\n";
        if (type=="airlift") answer+="1\n1\n2\n";
        bool issued=false;
        { ScriptedInput input(answer); issued=human.issueOrder(); }
        if (!check(issued && human.getHand()->size()==beforeCards-1,
                   "Human played card: "+type)) return 1;
        if (type=="reinforcement") {
            if (!check(human.getReinforcementPool()==beforePool+5 &&
                       human.getOrdersList()->size()==beforeOrders,
                       "Reinforcement adds five armies, no order")) return 1;
        } else {
            if (!check(human.getOrdersList()->size()==beforeOrders+1 &&
                       correctOrder(type,human.getOrdersList()->getOrder(beforeOrders)),
                       "Correct order created: "+type)) return 1;
        }
    }
    int before=human.getOrdersList()->size();
    bool deployed=false;
    { ScriptedInput input("1\n5\n"); deployed=human.issueOrder(); }
    if (!check(deployed && human.getReinforcementPool()==0 &&
               human.getOrdersList()->size()==before+1 &&
               dynamic_cast<Deploy*>(human.getOrdersList()->getOrder(before))!=nullptr,
               "After Reinforcement, mandatory Deploy works")) return 1;
    std::cout << "\nALL HUMAN CARD TESTS PASSED\n";
    std::cout << "Note: tests issuing, not final GameEngine execution.\n";
    return 0;
}

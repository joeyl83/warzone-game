#include "Player.h"
#include "PlayerStrategies.h"
#include "Map.h"
#include "Orders.h"
#include <iostream>

using namespace Warzone;

int main()
{
    // creating players
    Player attacker("Ali");
    Player defender("Sara");
    defender.setStrategy(new NeutralPlayerStrategy());

    // creating terretories
    Territory a;
    Territory b;

    a.territoryName = "A";
    b.territoryName = "B";

    // assigning terretories to players
    a.territoryUpdatePlayer(&attacker);
    attacker.addTerritory(&a);

    b.territoryUpdatePlayer(&defender);
    defender.addTerritory(&b);

    a.territoryBordersCount = 1;
    a.territoryBordersArray = new Territory *[1]{&b};

    b.territoryBordersCount = 1;
    b.territoryBordersArray = new Territory *[1]{&a};

    // Counting Failures
    int failures = 0;
    
    // check if defender has neutral strartegy

    auto before = defender.getOrdersList()->size();
    bool issued = defender.issueOrder();
    auto after = defender.getOrdersList()->size();

    if (issued == false && after == before)
    {
        std::cout << "PASS: Neutral added no new order\n";
    }
    else
    {
        std::cout << "FAIL: Check Neutral behavior\n";
        ++failures;
    }

    // atacker bombing defender
    Bomb bomb;
    bomb.setContext(&attacker, nullptr, &b);
    bomb.execute();

    // checking is deffenders strategy has changed from neutral to aggresive after having execute from bomb class
    std::cout << "Sara's strategy after Bomb: "
              << defender.getStrategy()->getName() << '\n';

    // setting deffender's strategy to neutral again
    defender.setStrategy(new NeutralPlayerStrategy());

    a.territoryTroopsCount = 5;
    b.territoryTroopsCount = 8;

    Advance advance;
    advance.setContext(&attacker, &a, &b, 2);
    advance.execute();

    std::cout << "Advance executed: " << std::boolalpha
              << advance.wasExecuted() << '\n';
    std::cout << "Sara's strategy after Advance: "
              << defender.getStrategy()->getName() << '\n';

    //========>Aggressive Game Strategy Testing
    Territory weak, strong;
    weak.territoryName = "Weak";
    strong.territoryName = "Strong";
    Player alex("Alex");
    alex.setStrategy(new AggressivePlayerStrategy());

    // assigning 2 for #soldeirs in weak terretory then assining weak to Alex
    weak.territoryTroopsCount = 2;
    weak.territoryUpdatePlayer(&alex);
    alex.addTerritory(&weak);

    ////assigning 8 for #soldeirs in strong terretory then assining strong to Alex
    strong.territoryTroopsCount = 8;
    strong.territoryUpdatePlayer(&alex);
    alex.addTerritory(&strong);

    // check if an aggressive player wants to defend does it out the stringest terretory at first or not
    auto defendList = alex.toDefend();
    if (defendList.size() == 2 && defendList.front() == &strong)
    {
        std::cout << "PASS: Aggressive chose the strongest territory first\n";
    }
    else
    {
        std::cout << "FAIL: Check Aggressive defense priority\n";
        ++failures;
    }

    // check if an aggressive player wants to attack does it
    //  Give Sara a new territory next to Alex's strongest territory.
    Territory enemy;
    enemy.territoryName = "Enemy";
    enemy.territoryTroopsCount = 3;
    enemy.territoryUpdatePlayer(&defender);
    defender.addTerritory(&enemy);

    // making them neighbor
    strong.territoryBordersCount = 1;
    strong.territoryBordersArray = new Territory *[1]{&enemy};
    enemy.territoryBordersCount = 1;
    enemy.territoryBordersArray = new Territory *[1]{&strong};

    // check if it knows  enemy as as an enemy and out it on toAttack list
    auto targets = alex.toAttack();
    if (targets.size() == 1 && targets.front() == &enemy)
    {
        std::cout << "PASS: Aggressive found the enemy territory\n";
    }
    else
    {
        std::cout << "FAIL: Check Aggressive attack targets\n";
        ++failures;
    }

    // it checks when its alex`s turn it chooses Advance to attack a neighboring enemy terretori
    alex.setReinforcementPool(0);
    auto orders = alex.getOrdersList();
    int beforeAttack = orders->size();
    bool attackIssued = alex.issueOrder();

    if (attackIssued && orders->size() == beforeAttack + 1 &&
        dynamic_cast<Advance *>(orders->getOrder(beforeAttack)) != nullptr)
    {
        std::cout << "PASS: Aggressive issued an Advance order\n";
    }
    else
    {
        std::cout << "FAIL: Expected an Advance order\n";
        ++failures;
    }

    //========>Human Game Strategy Testing
    alex.setStrategy(new HumanPlayerStrategy());
    // if reinforcement >0
    alex.setReinforcementPool(1);

    int beforeHuman = alex.getOrdersList()->size();
    bool humanIssued = alex.issueOrder();
    int afterHuman = alex.getOrdersList()->size();

    if (humanIssued && afterHuman == beforeHuman + 1 &&
        dynamic_cast<Deploy *>(alex.getOrdersList()->getOrder(beforeHuman)) != nullptr)
    {
        std::cout << "PASS: Human issued a Deploy order\n";
    }
    else
    {
        std::cout << "FAIL: Expected a Deploy order\n";
        ++failures;
    }

    // Test Human with zero reinforcements: choose an Advance order.
    alex.setReinforcementPool(0);

    int beforeAdvance = alex.getOrdersList()->size();
    bool humanIssuedAdvance = alex.issueOrder();
    int afterAdvance = alex.getOrdersList()->size();

    if (humanIssuedAdvance && afterAdvance == beforeAdvance + 1 &&
        dynamic_cast<Advance *>(alex.getOrdersList()->getOrder(beforeAdvance)) != nullptr)
    {
        std::cout << "PASS: Human issued an Advance order\n";
    }
    else
    {
        std::cout << "FAIL: Expected a new Advance order\n";
        ++failures;
    }

    // Checking Benevolent Strategy

// Creating players
Player benevolent("Alex");
Player enemyBnevol("Sara");

// Assigning strategy
benevolent.setStrategy(new BenevolentPlayerStrategy());

// Creating territories
Territory d;
Territory e;
Territory f;

d.territoryName = "D";
e.territoryName = "E";
f.territoryName = "F";

// Assigning territories
d.territoryUpdatePlayer(&benevolent);
benevolent.addTerritory(&d);

e.territoryUpdatePlayer(&benevolent);
benevolent.addTerritory(&e);

f.territoryUpdatePlayer(&enemyBnevol);
enemyBnevol.addTerritory(&f);

// Creating borders
d.territoryBordersCount = 1;
d.territoryBordersArray = new Territory*[1]{&e};

e.territoryBordersCount = 2;
e.territoryBordersArray = new Territory*[2]{&d, &f};

f.territoryBordersCount = 1;
f.territoryBordersArray = new Territory*[1]{&e};

// Testing toAttack()
auto benevolentAttackList = benevolent.toAttack();

if (benevolentAttackList.empty()) {
    std::cout << "PASS: Benevolent does not attack."
              << std::endl;
} else {
    ++failures;
    std::cout << "FAIL: Benevolent tries to attack."
              << std::endl;
}
// Assigning armies
d.territoryTroopsCount = 20;
e.territoryTroopsCount = 3;
f.territoryTroopsCount = 10;

// Testing toDefend()
auto benevolentDefendList = benevolent.toDefend();

if (!benevolentDefendList.empty() &&
    benevolentDefendList.front() == &e)
{
    std::cout << "PASS: Benevolent prioritizes the weakest territory."
              << std::endl;
}
else
{
    std::cout << "FAIL: Incorrect defense priority."<< std::endl;
    ++failures;
}

// Testing issueOrder()
benevolent.setReinforcementPool(10);

auto benevolentBefore = benevolent.getOrdersList()->size();

benevolent.issueOrder();

auto benevolentAfter = benevolent.getOrdersList()->size();

if (benevolentAfter > benevolentBefore)
{
    std::cout << "PASS: Benevolent issued an order." << std::endl;

    Order* newOrder =
        benevolent.getOrdersList()->getOrder(benevolentBefore);

    // Checking order type
    if (dynamic_cast<Deploy*>(newOrder) != nullptr)
    {
        std::cout << "PASS: Order is Deploy." << std::endl;

        newOrder->execute();

        // Checking deployment destination
        if (newOrder->wasExecuted() &&
            e.territoryTroopsCount == 13 &&
            d.territoryTroopsCount == 20)
        {
            std::cout << "PASS: All 10 armies deployed to E."
                      << std::endl;
        }
        else
        {
            std::cout << "FAIL: Incorrect deployment."<< std::endl;
            ++failures;
        }
    }
    else
    {
        std::cout << "FAIL: Order is not Deploy." << std::endl;
        ++failures;
    }
}
else
{
    std::cout << "FAIL: Benevolent did not issue an order."<< std::endl;
    ++failures;
}


// checking cheater
// Creating players
Player cheater("Jack");
Player enemyCheater("Emma");

// Assigning strategy
cheater.setStrategy(new CheaterPlayerStrategy());

// creating and assigning terretories
Territory g;
Territory h;
Territory j;

g.territoryName = "G";
h.territoryName = "H";
j.territoryName = "J";

g.territoryUpdatePlayer(&cheater);
cheater.addTerritory(&g);

h.territoryUpdatePlayer(&enemyCheater);
enemyCheater.addTerritory(&h);

j.territoryUpdatePlayer(&enemyCheater);
enemyCheater.addTerritory(&j);

// assigning armies
g.territoryTroopsCount = 2;
h.territoryTroopsCount = 20;
j.territoryTroopsCount = 50;

// Creating borders
g.territoryBordersCount = 1;
g.territoryBordersArray = new Territory*[1]{&h};

h.territoryBordersCount = 2;
h.territoryBordersArray = new Territory*[2]{&g, &j};

j.territoryBordersCount = 1;
j.territoryBordersArray = new Territory*[1]{&h};

// testing toAttack() in cheater strategy since we have g h j, after we call toAttack for cheater it should add its neigbhor to attack list which is h here.
auto cheaterAttackList = cheater.toAttack();

if (cheaterAttackList.size() == 1 &&
    cheaterAttackList.front() == &h)
{
    std::cout << "PASS: Cheater found the adjacent enemy territory."
              << std::endl;
}
else
{
    std::cout << "FAIL: Incorrect attack list." << std::endl;
    ++failures;
}

//todefend in cheater it should return list of terretories in any order
//added one more terretories to cheater to make our test more general
 Territory k;

k.territoryName = "K";
k.territoryTroopsCount = 5;

k.territoryUpdatePlayer(&cheater);
cheater.addTerritory(&k);

//putting territory k next to territory g
delete[] g.territoryBordersArray;
g.territoryBordersCount = 2;
g.territoryBordersArray = new Territory*[2]{&h, &k};

k.territoryBordersCount = 1;
k.territoryBordersArray = new Territory*[1]{&g};

// testing toDefend() in cheater strategy
auto cheaterDefendList = cheater.toDefend();

bool foundG = false;
bool foundK = false;

for (Territory* t : cheaterDefendList)
{
    if (t == &g)
        foundG = true;

    if (t == &k)
        foundK = true;
}

if (cheaterDefendList.size() == 2 && foundG && foundK)
{
    std::cout << "PASS: Cheater found both owned territories."
              << std::endl;
}
else
{
    std::cout << "FAIL: Incorrect defense list." << std::endl;
    ++failures;
}

// testing issueOrder() in cheater strategy
cheater.issueOrder();


//we first check territoy aspect if territory owner is cheater for h
if (h.territoryPlayer == &cheater &&
    j.territoryPlayer == &enemyCheater &&
    g.territoryPlayer == &cheater &&
    k.territoryPlayer == &cheater)
{
    std::cout << "PASS: Cheater conquered the correct territory."
              << std::endl;
}
else
{
    std::cout << "FAIL: Incorrect territory conquest."<< std::endl;
    ++failures;
}
//then since every player has list of territories, we should check from player aspect aslo

std::cout << "Cheater territories: ";

for (auto t : cheater.getTerritories())
{
    std::cout << t->territoryName << " ";
}

std::cout << std::endl;

std::cout << "Enemy territories: ";

for (auto t : enemyCheater.getTerritories())
{
    std::cout << t->territoryName << " ";
}

std::cout << std::endl;


return failures == 0 ? 0 : 1;
}
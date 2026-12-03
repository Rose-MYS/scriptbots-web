#ifndef WORLD_H
#define WORLD_H

#include "View.h"
#include "Agent.h"
#include "settings.h"
#include <vector>
#include <deque>
#include <string>

struct LifeRecord {
    int id, parentid, generation, birth, death;
};

struct Intervention {
    int step;
    std::string type;
    std::vector<double> args;
};
class World
{
public:
    World();
    ~World();
    
    // 2026 新增，原版没有
    void addFoodAt(float x, float y, float radius);
    int addAgentAt(float x, float y, int kind);
    int clearArea(float x, float y, float radius);
    bool forceReproduce(int id);
    int step() const { return elapsed; }
    const std::vector<Intervention>& interventions() const { return history; }
    bool lifeRecord(int id, LifeRecord& record) const;
    std::vector<LifeRecord> childrenOf(int id) const;

    void update();
    void reset();
    
    void draw(View* view, bool drawfood);
    
    bool isClosed() const;
    void setClosed(bool close);
    
    /**
     * Returns the number of herbivores and 
     * carnivores in the world.
     * first : num herbs
     * second : num carns
     */
    std::pair<int,int> numHerbCarnivores() const;
    
    int numAgents() const;
    int epoch() const;
    
    //mouse interaction
    void processMouse(int button, int state, int x, int y);

    void addNewByCrossover();
    void addRandomBots(int num);
    void addCarnivore();
    void addHerbivore();
    
    void positionOfInterest(int type, float &xi, float &yi);
    
    std::vector<int> numCarnivore;
    std::vector<int> numHerbivore; 
    int ptr;
    
private:
    void setInputs();
    void processOutputs();
    void brainsTick();  //takes in[] to out[] for every agent
    
    void writeReport();
    
    void reproduce(int ai, float MR, float MR2);
    
    int elapsed = 0;
    std::deque<LifeRecord> deceased;
    std::vector<Intervention> history;
    void archive(const Agent& agent);
    void paintFood(float x, float y, float radius, float value);

    int modcounter;
    int current_epoch;
    int idcounter;
    
    std::vector<Agent> agents;
    
    // food
    int FW;
    int FH;
    int fx;
    int fy;
    float food[conf::WIDTH/conf::CZ][conf::HEIGHT/conf::CZ];
    bool CLOSED; //if environment is closed, then no random bots are added per time interval
};

#endif // WORLD_H

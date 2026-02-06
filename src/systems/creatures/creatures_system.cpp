#include "creatures_system.hpp"

void creature_ai_system();
void creature_movment_system(float elapse_ms);
void ceature_attack_system(float elapse_ms);

void Creature_Systems::creatures_ai_system(){
    creature_ai_system();
}

void Creature_Systems::creatures_movement_system(float elapse_ms){
    creature_movment_system(elapse_ms);
}

void Creature_Systems::ceatures_attack_system(float elapse_ms){
    ceature_attack_system(elapse_ms);
}

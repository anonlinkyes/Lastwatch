#pragma once

#include "VillagerMotion.h"
#include "Arsenal.h"
#include "WatchGame.h"

namespace Watch::TeamKit
{
// Build once into shared scene batches. All non-hidden parts map onto
// existing villager joints, including the hinged group of a break action.
enum Part : int
{
    Body, Moving, Loader, Standard, Long, Short, Post0, Post1, Post2,
    Rear, Optic, Count
};
void make(Brush (&Parts)[Count],int Id);
int32 joint(int32 PartIndex,const Player& P);

// Call after the body gait, before appending the actor's world transform.
void pose(const Player& P,const Villager::State& Gait,float Clock,FTransform* Joints);
}

#pragma once

#include "FoeMotion.h"

namespace Watch::FoesArt
{
// Generate once per species. Every brush belongs to exactly one animated
// joint. Positions remain in the common rest frame, X toward the player.
void make(Brush (&Body)[FoeMotion::JointCount],int32 Kind);
}

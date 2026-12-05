#pragma once

// Single include for verified, engine-independent Geometry Dash 2.2081 ports.
// These APIs consume typed values and do not expose Cocos nodes, RobTop object
// offsets, or scene graph ownership.
#include "Gd22OriginalPredicates.h"
#include "Gd22GroundJumpEligibility.h"
#include "Gd22SlopeVelocity.h"
#include "Gd22VelocityQuantization.h"
#include "Gd22StepPlan.h"
#include "Gd22TriggeredIdRegistry.h"
#include "Gd22JumpVariableSnapshot.h"
#include "Gd22CountdownState.h"
#include "Gd22PowerOnObject.h"
#include "Gd22ObbProjection.h"
#include "Gd22SpawnTriggerAction.h"
#include "Gd22RingTouchDispatch.h"
#include "Gd22ObbCandidate.h"
#include "Gd22CollisionVTableContract.h"
#include "Gd22PlayerTouchedTriggerManifest.h"
#include "Gd22NativeFunctionManifest.h"
#include "Gd22FlipGravityManifest.h"
#include "Gd22NativeUpdateCallsiteManifest.h"
#include "Gd22HitGroundNoJump.h"
#include "Gd22ResetCollisionValues.h"
#include "Gd22ResetCollisionLog.h"
#include "Gd22UpdateTimeMod.h"
#include "Gd22ProcessMoveActionsStep.h"
#include "Gd22PlayerManagerDispatch.h"
#include "Gd22StopRotation.h"

#include "Gd22ReverseAuditManifest.h"
#include "Gd22UpdateCallsiteManifest.h"
#include "Gd22StableCandidateFilter.h"
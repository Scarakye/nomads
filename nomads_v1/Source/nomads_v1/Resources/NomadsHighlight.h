#pragma once

#include "CoreMinimal.h"

class AActor;

/** How strongly an environment object is outlined. */
enum class ENomadsHighlight : uint8
{
	None,
	Hover,    // cursor is over it
	Selected, // LMB-selected (sticks until something else is selected)
};

/**
 * Soft white outline for environment objects (resources, stockpile, props).
 *
 * How it works (reuses the nomad outline band's trick, Notes/look-dev.md): the object's meshes write a CUSTOM STENCIL
 * value, and a post-process material (M_ResourceHighlight, see Notes/interact-env.md) inks the pixels just outside
 * that stencil. Nomads use stencil 1..200, so highlights use 250 (hover) and 251 (selected): they never mix.
 * The material reads the same two numbers: change them in both places or not at all.
 */
struct NOMADS_V1_API FNomadsHighlight
{
	static constexpr int32 HoverStencil = 250;
	static constexpr int32 SelectedStencil = 251;
	/** The nomad band ignores stencil values at or above this (patched into M_OutlineBand by setup_highlight.py). */
	static constexpr int32 FirstHighlightStencil = 240;

	/** Sets (or clears) the outline on every visible mesh of Actor. A stockpile also outlines its piles. Safe to call every tick. */
	static void Apply(AActor* Actor, ENomadsHighlight Level);
};

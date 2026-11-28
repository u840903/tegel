#include "platform/input.h"

#include "platform/pd.h"

static bool discard_next_crank = true;
static bool was_docked = true;

void input_init(void)
{
	// The first crank change includes everything since the game started.
	discard_next_crank = true;
	was_docked = pd->system->isCrankDocked() != 0;
}

void input_discard_next_crank(void)
{
	discard_next_crank = true;
}

static int16_t to_hundredths(float degrees)
{
	float scaled = degrees * 100.0f;
	long rounded = (long)(scaled + (scaled >= 0.0f ? 0.5f : -0.5f));
	if (rounded > 32767) rounded = 32767;
	if (rounded < -32767) rounded = -32767;
	return (int16_t)rounded;
}

void input_read(GameInput* input)
{
	float change = pd->system->getCrankChange();
	bool docked = pd->system->isCrankDocked() != 0;

	// Turning the crank while it was docked or paused must not move the paddle.
	if (was_docked && !docked)
		discard_next_crank = true;
	was_docked = docked;

	if (docked || discard_next_crank) {
		change = 0.0f;
		discard_next_crank = false;
	}

	PDButtons current, pushed, released;
	pd->system->getButtonState(&current, &pushed, &released);

	input->crank_hundredths = to_hundredths(change);
	input->docked = docked;
	input->a_pressed = (pushed & kButtonA) != 0;
	input->b_pressed = (pushed & kButtonB) != 0;
}

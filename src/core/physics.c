#include "core/physics.h"

#include <math.h>

// sin and cos of 0..60 degrees, written out so the core needs no trig.
// Direction = (sin a, -cos a): up is negative y.
const float BOUNCE_DIRS[BOUNCE_DIR_COUNT][2] = {
	{ -0.86602540f, -0.50000000f },  // -60
	{ -0.76604444f, -0.64278761f },  // -50
	{ -0.64278761f, -0.76604444f },  // -40
	{ -0.50000000f, -0.86602540f },  // -30
	{ -0.34202014f, -0.93969262f },  // -20
	{ -0.17364818f, -0.98480775f },  // -10
	{  0.00000000f, -1.00000000f },  //   0
	{  0.17364818f, -0.98480775f },  // +10
	{  0.34202014f, -0.93969262f },  // +20
	{  0.50000000f, -0.86602540f },  // +30
	{  0.64278761f, -0.76604444f },  // +40
	{  0.76604444f, -0.64278761f },  // +50
	{  0.86602540f, -0.50000000f },  // +60
};

static float absf(float v)
{
	return v < 0.0f ? -v : v;
}

static float clampf(float v, float lo, float hi)
{
	return v < lo ? lo : (v > hi ? hi : v);
}

float physics_sensitivity(uint8_t index)
{
	switch (index) {
	case 0: return SENS_LOW;
	case 2: return SENS_HIGH;
	default: return SENS_MID;
	}
}

void paddle_apply_crank(Paddle* paddle, int16_t crank_hundredths, const Settings* settings)
{
	float degrees = (float)crank_hundredths / 100.0f;

	if (CRANK_BOOST && absf(degrees) > BOOST_THRESHOLD_DEG) {
		float extra = (absf(degrees) - BOOST_THRESHOLD_DEG) * BOOST_FACTOR;
		float boosted = BOOST_THRESHOLD_DEG + extra;
		degrees = degrees < 0.0f ? -boosted : boosted;
	}

	paddle->x += degrees * physics_sensitivity(settings->sensitivity);
	paddle->x = clampf(paddle->x, PADDLE_W / 2.0f, SCREEN_W - PADDLE_W / 2.0f);
}

void ball_launch(Ball* ball, float paddle_x, float speed)
{
	ball->x = paddle_x;
	ball->y = PADDLE_Y - PADDLE_H / 2.0f - BALL_R;
	ball->vx = 0.0f;
	ball->vy = -speed;
}

void physics_enforce_min_vy(Ball* ball, float speed)
{
	float min_vy = MIN_VY_RATIO * speed;
	if (absf(ball->vy) >= min_vy)
		return;

	float vy = ball->vy < 0.0f ? -min_vy : min_vy;
	float vx = sqrtf(speed * speed - vy * vy);
	ball->vx = ball->vx < 0.0f ? -vx : vx;
	ball->vy = vy;
}

// True if the ball's circle overlaps the axis-aligned rectangle given by its centre and size.
static bool circle_overlaps_rect(float cx, float cy, float r, float rx, float ry, float rw, float rh)
{
	float nearest_x = clampf(cx, rx - rw / 2.0f, rx + rw / 2.0f);
	float nearest_y = clampf(cy, ry - rh / 2.0f, ry + rh / 2.0f);
	float dx = cx - nearest_x;
	float dy = cy - nearest_y;
	return dx * dx + dy * dy < r * r;
}

static int substep_count(float speed)
{
	int n = (int)(speed / SUBSTEP_MAX);
	if ((float)n * SUBSTEP_MAX < speed)
		n++;
	return n < 1 ? 1 : n;
}

static void bounce_off_paddle(Ball* ball, const Paddle* paddle, float speed, EventList* events)
{
	// Hit offset across the paddle: -1 at the left end, +1 at the right end.
	float offset = clampf((ball->x - paddle->x) / (PADDLE_W / 2.0f), -1.0f, 1.0f);
	float scaled = offset * 6.0f;
	int index = (int)(scaled + (scaled >= 0.0f ? 0.5f : -0.5f)) + 6;
	if (index < 0) index = 0;
	if (index > BOUNCE_DIR_COUNT - 1) index = BOUNCE_DIR_COUNT - 1;

	ball->vx = BOUNCE_DIRS[index][0] * speed;
	ball->vy = BOUNCE_DIRS[index][1] * speed;
	physics_enforce_min_vy(ball, speed);

	// Push the ball above the paddle so it can't stick inside.
	ball->y = PADDLE_Y - PADDLE_H / 2.0f - BALL_R;

	events_push(events, EVENT_PADDLE_HIT, ball->x, ball->y);
}

bool ball_step(Game* game, int i, EventList* events)
{
	Ball* ball = &game->balls[i];
	int steps = substep_count(game->speed);
	float step_x = ball->vx / (float)steps;
	float step_y = ball->vy / (float)steps;

	for (int s = 0; s < steps; s++) {
		ball->x += step_x;
		ball->y += step_y;

		// Walls: left, right, top.
		if (ball->x - BALL_R < 0.0f) {
			ball->x = BALL_R;
			ball->vx = absf(ball->vx);
		} else if (ball->x + BALL_R > SCREEN_W) {
			ball->x = SCREEN_W - BALL_R;
			ball->vx = -absf(ball->vx);
		}
		if (ball->y - BALL_R < WALL_TOP) {
			ball->y = WALL_TOP + BALL_R;
			ball->vy = absf(ball->vy);
		}

		// Paddle: only balls moving down bounce. A side hit counts as a top hit.
		if (ball->vy > 0.0f &&
		    circle_overlaps_rect(ball->x, ball->y, BALL_R,
		                         game->paddle.x, PADDLE_Y, PADDLE_W, PADDLE_H)) {
			bounce_off_paddle(ball, &game->paddle, game->speed, events);
		}

		// Velocity may have changed this sub-step.
		step_x = ball->vx / (float)steps;
		step_y = ball->vy / (float)steps;

		if (ball->y > SCREEN_H)
			return false;
	}
	return true;
}

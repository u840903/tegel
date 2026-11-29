#include "core/replay_format.h"

#include <string.h>

static const uint8_t MAGIC[4] = { 'T', 'G', 'R', 'C' };

int16_t crank_to_hundredths(float degrees)
{
	float scaled = degrees * 100.0f;
	if (scaled > 32767.0f) return 32767;
	if (scaled < -32767.0f) return -32767;
	long rounded = (long)(scaled + (scaled >= 0.0f ? 0.5f : -0.5f));
	if (rounded > 32767) rounded = 32767;
	if (rounded < -32767) rounded = -32767;
	return (int16_t)rounded;
}

// ---- checksum (FNV-1a over 32-bit words) -----------------------------------

static uint32_t mix(uint32_t h, uint32_t v)
{
	for (int i = 0; i < 4; i++) {
		h ^= (v >> (8 * i)) & 0xFFu;
		h *= 16777619u;
	}
	return h;
}

static uint32_t mix_float(uint32_t h, float f)
{
	uint32_t bits;
	memcpy(&bits, &f, sizeof(bits));
	return mix(h, bits);
}

static uint32_t mix_settings(uint32_t h, const Settings* s)
{
	h = mix(h, s->sensitivity);
	h = mix(h, s->fast_start);
	return mix(h, s->stress);
}

static uint32_t mix_powers(uint32_t h, const Powers* p)
{
	h = mix(h, (uint32_t)p->fire_charges);
	h = mix(h, (uint32_t)p->unstoppable_charges);
	h = mix(h, (uint32_t)p->laser_frames);
	h = mix(h, (uint32_t)p->laser_pairs);
	for (int i = 0; i < MAX_SHOTS; i++) {
		h = mix(h, p->shots[i].active);
		if (!p->shots[i].active)
			continue;
		h = mix_float(h, p->shots[i].x);
		h = mix_float(h, p->shots[i].y);
	}
	return h;
}

uint32_t game_checksum(const Game* g)
{
	uint32_t h = 2166136261u;
	h = mix(h, (uint32_t)g->state);
	h = mix(h, (uint32_t)g->paused_from);
	h = mix(h, (uint32_t)g->state_timer);
	h = mix_settings(h, &g->settings);
	h = mix_settings(h, &g->menu_settings);
	h = mix_float(h, g->paddle.x);
	h = mix(h, (uint32_t)g->ball_count);
	for (int i = 0; i < g->ball_count; i++) {
		h = mix_float(h, g->balls[i].x);
		h = mix_float(h, g->balls[i].y);
		h = mix_float(h, g->balls[i].vx);
		h = mix_float(h, g->balls[i].vy);
		h = mix(h, g->balls[i].fire);
		h = mix(h, g->balls[i].unstoppable);
	}
	h = mix_float(h, g->speed);
	for (int r = 0; r < BRICK_ROWS; r++)
		for (int c = 0; c < BRICK_COLS; c++)
			h = mix(h, (uint32_t)g->bricks[r][c].alive | ((uint32_t)g->bricks[r][c].power << 1));
	h = mix(h, (uint32_t)g->bricks_left);
	h = mix(h, (uint32_t)g->bricks_broken);
	for (int i = 0; i < MAX_CAPSULES; i++) {
		h = mix(h, g->capsules[i].active);
		if (!g->capsules[i].active)
			continue;
		h = mix_float(h, g->capsules[i].x);
		h = mix_float(h, g->capsules[i].y);
		h = mix(h, g->capsules[i].power);
	}
	h = mix_powers(h, &g->powers);
	h = mix_float(h, g->slow);
	h = mix(h, (uint32_t)g->finale_frames);
	h = mix(h, (uint32_t)g->finale_row);
	h = mix(h, (uint32_t)g->finale_col);
	h = mix(h, g->finale_hit);
	h = mix(h, (uint32_t)g->time_frames);
	h = mix(h, (uint32_t)g->time_bonus);
	h = mix(h, (uint32_t)g->score);
	h = mix(h, (uint32_t)g->high_score);
	h = mix(h, g->new_high_score);
	h = mix(h, (uint32_t)g->lives);
	return mix(h, (uint32_t)g->level);
}

// ---- recording --------------------------------------------------------------

static bool settings_equal(const Settings* a, const Settings* b)
{
	return a->sensitivity == b->sensitivity && a->fast_start == b->fast_start &&
	       a->stress == b->stress;
}

void recording_start(Recording* rec, const char* commit, int level, int high_score,
                     const Settings* menu)
{
	memset(rec->commit, 0, sizeof(rec->commit));
	strncpy(rec->commit, commit, REPLAY_COMMIT_LEN - 1);
	rec->level = (uint8_t)level;
	rec->high_score = high_score;
	rec->settings_count = 1;
	rec->settings[0].frame = 0;
	rec->settings[0].settings = *menu;
	rec->frame_count = 0;
	rec->checksum_count = 0;
	rec->full = false;
}

bool recording_add_frame(Recording* rec, const GameInput* input, const Settings* menu)
{
	if (rec->full)
		return false;
	if (rec->frame_count >= REPLAY_MAX_FRAMES) {
		rec->full = true;
		return false;
	}
	const Settings* last = &rec->settings[rec->settings_count - 1].settings;
	if (!settings_equal(last, menu)) {
		if (rec->settings_count >= REPLAY_MAX_SETTINGS) {
			rec->full = true;
			return false;
		}
		rec->settings[rec->settings_count].frame = rec->frame_count;
		rec->settings[rec->settings_count].settings = *menu;
		rec->settings_count++;
	}
	rec->frames[rec->frame_count++] = *input;
	return true;
}

void recording_after_step(Recording* rec, const Game* game)
{
	if (rec->frame_count > 0 && rec->frame_count % REPLAY_CHECKSUM_EVERY == 0 &&
	    rec->checksum_count < rec->frame_count / REPLAY_CHECKSUM_EVERY &&
	    rec->checksum_count < REPLAY_MAX_CHECKSUMS)
		rec->checksums[rec->checksum_count++] = game_checksum(game);
}

// ---- encoding ---------------------------------------------------------------

typedef struct {
	uint8_t* out;
	size_t cap;
	size_t pos;
	bool ok;
} Writer;

static void put8(Writer* w, uint8_t v)
{
	if (w->pos >= w->cap) {
		w->ok = false;
		return;
	}
	w->out[w->pos++] = v;
}

static void put16(Writer* w, uint16_t v)
{
	put8(w, (uint8_t)(v & 0xFFu));
	put8(w, (uint8_t)(v >> 8));
}

static void put32(Writer* w, uint32_t v)
{
	put16(w, (uint16_t)(v & 0xFFFFu));
	put16(w, (uint16_t)(v >> 16));
}

static uint8_t settings_flags(const Settings* s)
{
	return (uint8_t)((s->fast_start ? 1u : 0u) | (s->stress ? 2u : 0u));
}

static uint8_t input_flags(const GameInput* in)
{
	return (uint8_t)((in->docked ? 1u : 0u) | (in->a_pressed ? 2u : 0u) | (in->b_pressed ? 4u : 0u));
}

size_t recording_encode(const Recording* rec, uint8_t* out, size_t cap)
{
	Writer w = { out, cap, 0, true };
	for (int i = 0; i < 4; i++)
		put8(&w, MAGIC[i]);
	put16(&w, REPLAY_VERSION);
	for (int i = 0; i < REPLAY_COMMIT_LEN; i++)
		put8(&w, (uint8_t)rec->commit[i]);
	put8(&w, rec->level);
	put32(&w, (uint32_t)rec->high_score);

	put16(&w, rec->settings_count);
	for (int i = 0; i < rec->settings_count; i++) {
		put32(&w, rec->settings[i].frame);
		put8(&w, rec->settings[i].settings.sensitivity);
		put8(&w, settings_flags(&rec->settings[i].settings));
	}

	put32(&w, rec->frame_count);
	for (uint32_t i = 0; i < rec->frame_count; i++) {
		put16(&w, (uint16_t)rec->frames[i].crank_hundredths);
		put8(&w, input_flags(&rec->frames[i]));
	}

	put32(&w, rec->checksum_count);
	for (uint32_t i = 0; i < rec->checksum_count; i++)
		put32(&w, rec->checksums[i]);

	return w.ok ? w.pos : 0;
}

// ---- decoding ---------------------------------------------------------------

typedef struct {
	const uint8_t* data;
	size_t len;
	size_t pos;
	bool ok;
} Reader;

static uint8_t get8(Reader* r)
{
	if (r->pos >= r->len) {
		r->ok = false;
		return 0;
	}
	return r->data[r->pos++];
}

static uint16_t get16(Reader* r)
{
	uint16_t lo = get8(r);
	uint16_t hi = get8(r);
	return (uint16_t)(lo | (hi << 8));
}

static uint32_t get32(Reader* r)
{
	uint32_t lo = get16(r);
	uint32_t hi = get16(r);
	return lo | (hi << 16);
}

bool recording_decode(const uint8_t* data, size_t len, Recording* rec, const char** error)
{
	Reader r = { data, len, 0, true };
	*error = NULL;

	for (int i = 0; i < 4; i++)
		if (get8(&r) != MAGIC[i]) {
			*error = "not a Tegel recording";
			return false;
		}
	if (get16(&r) != REPLAY_VERSION) {
		*error = "unknown recording version";
		return false;
	}
	for (int i = 0; i < REPLAY_COMMIT_LEN; i++)
		rec->commit[i] = (char)get8(&r);
	rec->commit[REPLAY_COMMIT_LEN - 1] = '\0';
	rec->level = get8(&r);
	rec->high_score = (int32_t)get32(&r);

	rec->settings_count = get16(&r);
	if (rec->settings_count < 1 || rec->settings_count > REPLAY_MAX_SETTINGS) {
		*error = "bad settings count";
		return false;
	}
	for (int i = 0; i < rec->settings_count; i++) {
		rec->settings[i].frame = get32(&r);
		rec->settings[i].settings.sensitivity = get8(&r);
		uint8_t flags = get8(&r);
		rec->settings[i].settings.fast_start = (flags & 1u) != 0;
		rec->settings[i].settings.stress = (flags & 2u) != 0;
	}

	rec->frame_count = get32(&r);
	if (rec->frame_count > REPLAY_MAX_FRAMES) {
		*error = "bad frame count";
		return false;
	}
	for (uint32_t i = 0; i < rec->frame_count; i++) {
		rec->frames[i].crank_hundredths = (int16_t)get16(&r);
		uint8_t flags = get8(&r);
		rec->frames[i].docked = (flags & 1u) != 0;
		rec->frames[i].a_pressed = (flags & 2u) != 0;
		rec->frames[i].b_pressed = (flags & 4u) != 0;
	}

	rec->checksum_count = get32(&r);
	if (rec->checksum_count > REPLAY_MAX_CHECKSUMS) {
		*error = "bad checksum count";
		return false;
	}
	for (uint32_t i = 0; i < rec->checksum_count; i++)
		rec->checksums[i] = get32(&r);

	rec->full = false;
	if (!r.ok) {
		*error = "file is cut short";
		return false;
	}
	return true;
}

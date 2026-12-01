// MK1_SMS - Sgt. Helmet, Edicion Definitiva
// on_enems_killed.h: enemy gpit (type _en_t) has just been killed.
// (CPC my/ci/on_enems_killed.h + enems_custom_respawn.h)
// Ghosts (fanties, type 6) give a key and stay dead (PERSISTENT_DEATHS_CUSTOM);
// the rest come back when the room is entered again.

if (_en_t == 6) {
	++ pkeys;
	ep_dead [en_offs + gpit] = 1;
	sfx_play (SFX_OBJECT, 1);
}

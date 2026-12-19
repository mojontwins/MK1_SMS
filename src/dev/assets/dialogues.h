// MK1_SMS - template
// Dialogues for textbox_dialogue_do (from, to). Only used with
// ENABLE_TEXT_BOX and TEXT_BOX_DIALOGUES (config.h).
// Capital letters. Up to 6 lines of 20 characters, 18 with a portrait;
// % = next line.

// Who speaks in each one: a cell of spr_hs (assets/metasprites.h), 0 = nobody
const unsigned char dialogue_portraits [] = {
	0, 1
};

// What they say
const unsigned char * const dialogue_texts [] = {
	"HOLA, LALA.",
	"SOY UNA PIRULETA.%COGEME."
};

// MK1_SMS - the functions that follow go to the fixed banks (engine/banked.h)
#ifdef CODE_BANK
	#pragma codeseg code_compiler

	// The pragma only moves C functions: sccz80 writes the SECTION line when
	// the next function starts. A file-level #asm block between here and that
	// function would stay in the code bank, so switch the section for it too.
	#asm
			SECTION	code_compiler
	#endasm
#endif

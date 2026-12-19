// made by build.py, do not edit
window.DECK = [
{
"img": "slides/p-001.png",
"frame": 1,
"number": 1,
"backup": false,
"speaker": "Mohamed Emad",
"note": "Ask the room: this was a midterm question, who remembers their answer? The usual answer: CISC has fewer, more powerful instructions, RISC has many simple ones. We did not want to stop at the definition, so we built a tool that writes the same program both ways and counts the size and the instructions run. The next slide shows the difference on one line."
},
{
"img": "slides/p-002.png",
"frame": 2,
"number": 2,
"backup": false,
"speaker": "Mohamed Emad",
"note": "CISC = fewer, more powerful instructions. RISC = many simple ones. Same job: 1 line vs 3."
},
{
"img": "slides/p-003.png",
"frame": 2,
"number": 2,
"backup": false,
"speaker": "Mohamed Emad",
"note": "CISC = fewer, more powerful instructions. RISC = many simple ones. Same job: 1 line vs 3."
},
{
"img": "slides/p-004.png",
"frame": 2,
"number": 2,
"backup": false,
"speaker": "Mohamed Emad",
"note": "CISC = fewer, more powerful instructions. RISC = many simple ones. Same job: 1 line vs 3."
},
{
"img": "slides/p-005.png",
"frame": 2,
"number": 2,
"backup": false,
"speaker": "Mohamed Emad",
"note": "CISC = fewer, more powerful instructions. RISC = many simple ones. Same job: 1 line vs 3."
},
{
"img": "slides/p-006.png",
"frame": 2,
"number": 2,
"backup": false,
"speaker": "Mohamed Emad",
"note": "CISC = fewer, more powerful instructions. RISC = many simple ones. Same job: 1 line vs 3."
},
{
"img": "slides/p-007.png",
"frame": 3,
"number": 3,
"backup": false,
"speaker": "Mohamed Emad",
"note": "Click by click: one x86 instruction goes into the decoder, comes out as three simple micro-ops (the same three steps as the last slide), and only those run. Then our row: cmips does the same split, but in software, so you can read its output."
},
{
"img": "slides/p-008.png",
"frame": 3,
"number": 3,
"backup": false,
"speaker": "Mohamed Emad",
"note": "Click by click: one x86 instruction goes into the decoder, comes out as three simple micro-ops (the same three steps as the last slide), and only those run. Then our row: cmips does the same split, but in software, so you can read its output."
},
{
"img": "slides/p-009.png",
"frame": 3,
"number": 3,
"backup": false,
"speaker": "Mohamed Emad",
"note": "Click by click: one x86 instruction goes into the decoder, comes out as three simple micro-ops (the same three steps as the last slide), and only those run. Then our row: cmips does the same split, but in software, so you can read its output."
},
{
"img": "slides/p-010.png",
"frame": 3,
"number": 3,
"backup": false,
"speaker": "Mohamed Emad",
"note": "Click by click: one x86 instruction goes into the decoder, comes out as three simple micro-ops (the same three steps as the last slide), and only those run. Then our row: cmips does the same split, but in software, so you can read its output."
},
{
"img": "slides/p-011.png",
"frame": 3,
"number": 3,
"backup": false,
"speaker": "Mohamed Emad",
"note": "Click by click: one x86 instruction goes into the decoder, comes out as three simple micro-ops (the same three steps as the last slide), and only those run. Then our row: cmips does the same split, but in software, so you can read its output."
},
{
"img": "slides/p-012.png",
"frame": 3,
"number": 3,
"backup": false,
"speaker": "Mohamed Emad",
"note": "Click by click: one x86 instruction goes into the decoder, comes out as three simple micro-ops (the same three steps as the last slide), and only those run. Then our row: cmips does the same split, but in software, so you can read its output."
},
{
"img": "slides/p-013.png",
"frame": 4,
"number": 4,
"backup": false,
"speaker": "Mohamed Emad",
"note": "Start from MIPS everyone knows, then change one thing at a time: first the dotted box shows what is about to go, then the next click replaces it (red goes away, orange is what we write instead). The array index: cmips does the sll. add straight into memory, no lw/sw. print is not built in, so we define it ourselves with .inst, right in the program: name print, one memory operand (M), %0 is that operand. Then move it into io.cmh and .include it, so other programs can use it. End: 9 lines for 14, and cmips writes exactly the 14 instructions we wrote by hand. (cmp, exit and the other instructions come later.) $t8, $t9, $at are kept for the tool; using them is an error. Next: how cmips does it."
},
{
"img": "slides/p-014.png",
"frame": 4,
"number": 4,
"backup": false,
"speaker": "Mohamed Emad",
"note": "Start from MIPS everyone knows, then change one thing at a time: first the dotted box shows what is about to go, then the next click replaces it (red goes away, orange is what we write instead). The array index: cmips does the sll. add straight into memory, no lw/sw. print is not built in, so we define it ourselves with .inst, right in the program: name print, one memory operand (M), %0 is that operand. Then move it into io.cmh and .include it, so other programs can use it. End: 9 lines for 14, and cmips writes exactly the 14 instructions we wrote by hand. (cmp, exit and the other instructions come later.) $t8, $t9, $at are kept for the tool; using them is an error. Next: how cmips does it."
},
{
"img": "slides/p-015.png",
"frame": 4,
"number": 4,
"backup": false,
"speaker": "Mohamed Emad",
"note": "Start from MIPS everyone knows, then change one thing at a time: first the dotted box shows what is about to go, then the next click replaces it (red goes away, orange is what we write instead). The array index: cmips does the sll. add straight into memory, no lw/sw. print is not built in, so we define it ourselves with .inst, right in the program: name print, one memory operand (M), %0 is that operand. Then move it into io.cmh and .include it, so other programs can use it. End: 9 lines for 14, and cmips writes exactly the 14 instructions we wrote by hand. (cmp, exit and the other instructions come later.) $t8, $t9, $at are kept for the tool; using them is an error. Next: how cmips does it."
},
{
"img": "slides/p-016.png",
"frame": 4,
"number": 4,
"backup": false,
"speaker": "Mohamed Emad",
"note": "Start from MIPS everyone knows, then change one thing at a time: first the dotted box shows what is about to go, then the next click replaces it (red goes away, orange is what we write instead). The array index: cmips does the sll. add straight into memory, no lw/sw. print is not built in, so we define it ourselves with .inst, right in the program: name print, one memory operand (M), %0 is that operand. Then move it into io.cmh and .include it, so other programs can use it. End: 9 lines for 14, and cmips writes exactly the 14 instructions we wrote by hand. (cmp, exit and the other instructions come later.) $t8, $t9, $at are kept for the tool; using them is an error. Next: how cmips does it."
},
{
"img": "slides/p-017.png",
"frame": 4,
"number": 4,
"backup": false,
"speaker": "Mohamed Emad",
"note": "Start from MIPS everyone knows, then change one thing at a time: first the dotted box shows what is about to go, then the next click replaces it (red goes away, orange is what we write instead). The array index: cmips does the sll. add straight into memory, no lw/sw. print is not built in, so we define it ourselves with .inst, right in the program: name print, one memory operand (M), %0 is that operand. Then move it into io.cmh and .include it, so other programs can use it. End: 9 lines for 14, and cmips writes exactly the 14 instructions we wrote by hand. (cmp, exit and the other instructions come later.) $t8, $t9, $at are kept for the tool; using them is an error. Next: how cmips does it."
},
{
"img": "slides/p-018.png",
"frame": 4,
"number": 4,
"backup": false,
"speaker": "Mohamed Emad",
"note": "Start from MIPS everyone knows, then change one thing at a time: first the dotted box shows what is about to go, then the next click replaces it (red goes away, orange is what we write instead). The array index: cmips does the sll. add straight into memory, no lw/sw. print is not built in, so we define it ourselves with .inst, right in the program: name print, one memory operand (M), %0 is that operand. Then move it into io.cmh and .include it, so other programs can use it. End: 9 lines for 14, and cmips writes exactly the 14 instructions we wrote by hand. (cmp, exit and the other instructions come later.) $t8, $t9, $at are kept for the tool; using them is an error. Next: how cmips does it."
},
{
"img": "slides/p-019.png",
"frame": 4,
"number": 4,
"backup": false,
"speaker": "Mohamed Emad",
"note": "Start from MIPS everyone knows, then change one thing at a time: first the dotted box shows what is about to go, then the next click replaces it (red goes away, orange is what we write instead). The array index: cmips does the sll. add straight into memory, no lw/sw. print is not built in, so we define it ourselves with .inst, right in the program: name print, one memory operand (M), %0 is that operand. Then move it into io.cmh and .include it, so other programs can use it. End: 9 lines for 14, and cmips writes exactly the 14 instructions we wrote by hand. (cmp, exit and the other instructions come later.) $t8, $t9, $at are kept for the tool; using them is an error. Next: how cmips does it."
},
{
"img": "slides/p-020.png",
"frame": 4,
"number": 4,
"backup": false,
"speaker": "Mohamed Emad",
"note": "Start from MIPS everyone knows, then change one thing at a time: first the dotted box shows what is about to go, then the next click replaces it (red goes away, orange is what we write instead). The array index: cmips does the sll. add straight into memory, no lw/sw. print is not built in, so we define it ourselves with .inst, right in the program: name print, one memory operand (M), %0 is that operand. Then move it into io.cmh and .include it, so other programs can use it. End: 9 lines for 14, and cmips writes exactly the 14 instructions we wrote by hand. (cmp, exit and the other instructions come later.) $t8, $t9, $at are kept for the tool; using them is an error. Next: how cmips does it."
},
{
"img": "slides/p-021.png",
"frame": 4,
"number": 4,
"backup": false,
"speaker": "Mohamed Emad",
"note": "Start from MIPS everyone knows, then change one thing at a time: first the dotted box shows what is about to go, then the next click replaces it (red goes away, orange is what we write instead). The array index: cmips does the sll. add straight into memory, no lw/sw. print is not built in, so we define it ourselves with .inst, right in the program: name print, one memory operand (M), %0 is that operand. Then move it into io.cmh and .include it, so other programs can use it. End: 9 lines for 14, and cmips writes exactly the 14 instructions we wrote by hand. (cmp, exit and the other instructions come later.) $t8, $t9, $at are kept for the tool; using them is an error. Next: how cmips does it."
},
{
"img": "slides/p-022.png",
"frame": 4,
"number": 4,
"backup": false,
"speaker": "Mohamed Emad",
"note": "Start from MIPS everyone knows, then change one thing at a time: first the dotted box shows what is about to go, then the next click replaces it (red goes away, orange is what we write instead). The array index: cmips does the sll. add straight into memory, no lw/sw. print is not built in, so we define it ourselves with .inst, right in the program: name print, one memory operand (M), %0 is that operand. Then move it into io.cmh and .include it, so other programs can use it. End: 9 lines for 14, and cmips writes exactly the 14 instructions we wrote by hand. (cmp, exit and the other instructions come later.) $t8, $t9, $at are kept for the tool; using them is an error. Next: how cmips does it."
},
{
"img": "slides/p-023.png",
"frame": 5,
"number": 5,
"backup": false,
"speaker": "Mohamed Emad",
"note": "Click by click: the program we write; Unfold turns it into plain MIPS; it reads every template first (the library, .include files, .inst in the program), so a program can use an instruction it defines further down; Optimize cleans the result (only with -O1, Noran&#x27;s part); the assembler (MARS or GNU as) turns it into machine code, and the dashed box is cmips. Then inside Unfold, for each line: read the operands to get their kinds, find the template with that name and those kinds, fill in the operands, write the MIPS under a &quot;# line N&quot; comment. The next slides: the templates, then the memory forms."
},
{
"img": "slides/p-024.png",
"frame": 5,
"number": 5,
"backup": false,
"speaker": "Mohamed Emad",
"note": "Click by click: the program we write; Unfold turns it into plain MIPS; it reads every template first (the library, .include files, .inst in the program), so a program can use an instruction it defines further down; Optimize cleans the result (only with -O1, Noran&#x27;s part); the assembler (MARS or GNU as) turns it into machine code, and the dashed box is cmips. Then inside Unfold, for each line: read the operands to get their kinds, find the template with that name and those kinds, fill in the operands, write the MIPS under a &quot;# line N&quot; comment. The next slides: the templates, then the memory forms."
},
{
"img": "slides/p-025.png",
"frame": 5,
"number": 5,
"backup": false,
"speaker": "Mohamed Emad",
"note": "Click by click: the program we write; Unfold turns it into plain MIPS; it reads every template first (the library, .include files, .inst in the program), so a program can use an instruction it defines further down; Optimize cleans the result (only with -O1, Noran&#x27;s part); the assembler (MARS or GNU as) turns it into machine code, and the dashed box is cmips. Then inside Unfold, for each line: read the operands to get their kinds, find the template with that name and those kinds, fill in the operands, write the MIPS under a &quot;# line N&quot; comment. The next slides: the templates, then the memory forms."
},
{
"img": "slides/p-026.png",
"frame": 5,
"number": 5,
"backup": false,
"speaker": "Mohamed Emad",
"note": "Click by click: the program we write; Unfold turns it into plain MIPS; it reads every template first (the library, .include files, .inst in the program), so a program can use an instruction it defines further down; Optimize cleans the result (only with -O1, Noran&#x27;s part); the assembler (MARS or GNU as) turns it into machine code, and the dashed box is cmips. Then inside Unfold, for each line: read the operands to get their kinds, find the template with that name and those kinds, fill in the operands, write the MIPS under a &quot;# line N&quot; comment. The next slides: the templates, then the memory forms."
},
{
"img": "slides/p-027.png",
"frame": 5,
"number": 5,
"backup": false,
"speaker": "Mohamed Emad",
"note": "Click by click: the program we write; Unfold turns it into plain MIPS; it reads every template first (the library, .include files, .inst in the program), so a program can use an instruction it defines further down; Optimize cleans the result (only with -O1, Noran&#x27;s part); the assembler (MARS or GNU as) turns it into machine code, and the dashed box is cmips. Then inside Unfold, for each line: read the operands to get their kinds, find the template with that name and those kinds, fill in the operands, write the MIPS under a &quot;# line N&quot; comment. The next slides: the templates, then the memory forms."
},
{
"img": "slides/p-028.png",
"frame": 5,
"number": 5,
"backup": false,
"speaker": "Mohamed Emad",
"note": "Click by click: the program we write; Unfold turns it into plain MIPS; it reads every template first (the library, .include files, .inst in the program), so a program can use an instruction it defines further down; Optimize cleans the result (only with -O1, Noran&#x27;s part); the assembler (MARS or GNU as) turns it into machine code, and the dashed box is cmips. Then inside Unfold, for each line: read the operands to get their kinds, find the template with that name and those kinds, fill in the operands, write the MIPS under a &quot;# line N&quot; comment. The next slides: the templates, then the memory forms."
},
{
"img": "slides/p-029.png",
"frame": 5,
"number": 5,
"backup": false,
"speaker": "Mohamed Emad",
"note": "Click by click: the program we write; Unfold turns it into plain MIPS; it reads every template first (the library, .include files, .inst in the program), so a program can use an instruction it defines further down; Optimize cleans the result (only with -O1, Noran&#x27;s part); the assembler (MARS or GNU as) turns it into machine code, and the dashed box is cmips. Then inside Unfold, for each line: read the operands to get their kinds, find the template with that name and those kinds, fill in the operands, write the MIPS under a &quot;# line N&quot; comment. The next slides: the templates, then the memory forms."
},
{
"img": "slides/p-030.png",
"frame": 6,
"number": 6,
"backup": false,
"speaker": "Mohamed Emad",
"note": "New instructions need no change to the C code. Click 3: cmips needs no table of names to find the kinds: a $ is a register, a number is an immediate, parentheses or a plain name is memory, a plain name can also be a label (L, the target of a jump: jmp done), $f is a float register."
},
{
"img": "slides/p-031.png",
"frame": 6,
"number": 6,
"backup": false,
"speaker": "Mohamed Emad",
"note": "New instructions need no change to the C code. Click 3: cmips needs no table of names to find the kinds: a $ is a register, a number is an immediate, parentheses or a plain name is memory, a plain name can also be a label (L, the target of a jump: jmp done), $f is a float register."
},
{
"img": "slides/p-032.png",
"frame": 6,
"number": 6,
"backup": false,
"speaker": "Mohamed Emad",
"note": "New instructions need no change to the C code. Click 3: cmips needs no table of names to find the kinds: a $ is a register, a number is an immediate, parentheses or a plain name is memory, a plain name can also be a label (L, the target of a jump: jmp done), $f is a float register."
},
{
"img": "slides/p-033.png",
"frame": 6,
"number": 6,
"backup": false,
"speaker": "Mohamed Emad",
"note": "New instructions need no change to the C code. Click 3: cmips needs no table of names to find the kinds: a $ is a register, a number is an immediate, parentheses or a plain name is memory, a plain name can also be a label (L, the target of a jump: jmp done), $f is a float register."
},
{
"img": "slides/p-034.png",
"frame": 7,
"number": 7,
"backup": false,
"speaker": "Mohamed Emad",
"note": "These are the two forms that do not exist in MIPS. Click 1-2: the scaled index. cmips computes the address in $t8 before the template (scale 1 is a move, 2/4/8 a shift), and the template just gets arr($t8). Click 3-4: post-increment, like walking an array with a pointer: the template gets 0($s0), cmips adds the addiu after it. So one template, like add RM, works with every memory form. Click 5: the catch. cmp puts its result in $t8, which would overwrite the address, so cmips refuses (real message). Scale 3 is also an error: &quot;scale must be 1, 2, 4 or 8&quot;."
},
{
"img": "slides/p-035.png",
"frame": 7,
"number": 7,
"backup": false,
"speaker": "Mohamed Emad",
"note": "These are the two forms that do not exist in MIPS. Click 1-2: the scaled index. cmips computes the address in $t8 before the template (scale 1 is a move, 2/4/8 a shift), and the template just gets arr($t8). Click 3-4: post-increment, like walking an array with a pointer: the template gets 0($s0), cmips adds the addiu after it. So one template, like add RM, works with every memory form. Click 5: the catch. cmp puts its result in $t8, which would overwrite the address, so cmips refuses (real message). Scale 3 is also an error: &quot;scale must be 1, 2, 4 or 8&quot;."
},
{
"img": "slides/p-036.png",
"frame": 7,
"number": 7,
"backup": false,
"speaker": "Mohamed Emad",
"note": "These are the two forms that do not exist in MIPS. Click 1-2: the scaled index. cmips computes the address in $t8 before the template (scale 1 is a move, 2/4/8 a shift), and the template just gets arr($t8). Click 3-4: post-increment, like walking an array with a pointer: the template gets 0($s0), cmips adds the addiu after it. So one template, like add RM, works with every memory form. Click 5: the catch. cmp puts its result in $t8, which would overwrite the address, so cmips refuses (real message). Scale 3 is also an error: &quot;scale must be 1, 2, 4 or 8&quot;."
},
{
"img": "slides/p-037.png",
"frame": 7,
"number": 7,
"backup": false,
"speaker": "Mohamed Emad",
"note": "These are the two forms that do not exist in MIPS. Click 1-2: the scaled index. cmips computes the address in $t8 before the template (scale 1 is a move, 2/4/8 a shift), and the template just gets arr($t8). Click 3-4: post-increment, like walking an array with a pointer: the template gets 0($s0), cmips adds the addiu after it. So one template, like add RM, works with every memory form. Click 5: the catch. cmp puts its result in $t8, which would overwrite the address, so cmips refuses (real message). Scale 3 is also an error: &quot;scale must be 1, 2, 4 or 8&quot;."
},
{
"img": "slides/p-038.png",
"frame": 7,
"number": 7,
"backup": false,
"speaker": "Mohamed Emad",
"note": "These are the two forms that do not exist in MIPS. Click 1-2: the scaled index. cmips computes the address in $t8 before the template (scale 1 is a move, 2/4/8 a shift), and the template just gets arr($t8). Click 3-4: post-increment, like walking an array with a pointer: the template gets 0($s0), cmips adds the addiu after it. So one template, like add RM, works with every memory form. Click 5: the catch. cmp puts its result in $t8, which would overwrite the address, so cmips refuses (real message). Scale 3 is also an error: &quot;scale must be 1, 2, 4 or 8&quot;."
},
{
"img": "slides/p-039.png",
"frame": 8,
"number": 8,
"backup": false,
"speaker": "Mohamed Emad",
"note": "Same program, two systems: MARS, and real Linux on MIPS (QEMU runs the Linux kernel&#x27;s system calls). Click 1: a constant with a value per target; no target= is the default. Click 2: a template uses it as %SYS_EXIT. Click 3: a template only for Linux; one that names the target wins, and on Linux exit also sets the exit status in $a0. Clicks 4 and 5: the same line on each machine; the rest of the program is the same MIPS. Click 6: print_int calls a helper on Linux (rt/linux/print_int.s) that divides by 10 and writes the digits. Same idea as x86: the program stays, the layer underneath changes. If asked: cmips -D SYS_EXIT=n sets a constant; GNU as has no subi, so sub M, I also gets a Linux template. Built by Muhammad Khiry. Handoff: &quot;...so the output is correct, but it&#x27;s full of waste. Noran will show where it comes from.&quot;"
},
{
"img": "slides/p-040.png",
"frame": 8,
"number": 8,
"backup": false,
"speaker": "Mohamed Emad",
"note": "Same program, two systems: MARS, and real Linux on MIPS (QEMU runs the Linux kernel&#x27;s system calls). Click 1: a constant with a value per target; no target= is the default. Click 2: a template uses it as %SYS_EXIT. Click 3: a template only for Linux; one that names the target wins, and on Linux exit also sets the exit status in $a0. Clicks 4 and 5: the same line on each machine; the rest of the program is the same MIPS. Click 6: print_int calls a helper on Linux (rt/linux/print_int.s) that divides by 10 and writes the digits. Same idea as x86: the program stays, the layer underneath changes. If asked: cmips -D SYS_EXIT=n sets a constant; GNU as has no subi, so sub M, I also gets a Linux template. Built by Muhammad Khiry. Handoff: &quot;...so the output is correct, but it&#x27;s full of waste. Noran will show where it comes from.&quot;"
},
{
"img": "slides/p-041.png",
"frame": 8,
"number": 8,
"backup": false,
"speaker": "Mohamed Emad",
"note": "Same program, two systems: MARS, and real Linux on MIPS (QEMU runs the Linux kernel&#x27;s system calls). Click 1: a constant with a value per target; no target= is the default. Click 2: a template uses it as %SYS_EXIT. Click 3: a template only for Linux; one that names the target wins, and on Linux exit also sets the exit status in $a0. Clicks 4 and 5: the same line on each machine; the rest of the program is the same MIPS. Click 6: print_int calls a helper on Linux (rt/linux/print_int.s) that divides by 10 and writes the digits. Same idea as x86: the program stays, the layer underneath changes. If asked: cmips -D SYS_EXIT=n sets a constant; GNU as has no subi, so sub M, I also gets a Linux template. Built by Muhammad Khiry. Handoff: &quot;...so the output is correct, but it&#x27;s full of waste. Noran will show where it comes from.&quot;"
},
{
"img": "slides/p-042.png",
"frame": 8,
"number": 8,
"backup": false,
"speaker": "Mohamed Emad",
"note": "Same program, two systems: MARS, and real Linux on MIPS (QEMU runs the Linux kernel&#x27;s system calls). Click 1: a constant with a value per target; no target= is the default. Click 2: a template uses it as %SYS_EXIT. Click 3: a template only for Linux; one that names the target wins, and on Linux exit also sets the exit status in $a0. Clicks 4 and 5: the same line on each machine; the rest of the program is the same MIPS. Click 6: print_int calls a helper on Linux (rt/linux/print_int.s) that divides by 10 and writes the digits. Same idea as x86: the program stays, the layer underneath changes. If asked: cmips -D SYS_EXIT=n sets a constant; GNU as has no subi, so sub M, I also gets a Linux template. Built by Muhammad Khiry. Handoff: &quot;...so the output is correct, but it&#x27;s full of waste. Noran will show where it comes from.&quot;"
},
{
"img": "slides/p-043.png",
"frame": 8,
"number": 8,
"backup": false,
"speaker": "Mohamed Emad",
"note": "Same program, two systems: MARS, and real Linux on MIPS (QEMU runs the Linux kernel&#x27;s system calls). Click 1: a constant with a value per target; no target= is the default. Click 2: a template uses it as %SYS_EXIT. Click 3: a template only for Linux; one that names the target wins, and on Linux exit also sets the exit status in $a0. Clicks 4 and 5: the same line on each machine; the rest of the program is the same MIPS. Click 6: print_int calls a helper on Linux (rt/linux/print_int.s) that divides by 10 and writes the digits. Same idea as x86: the program stays, the layer underneath changes. If asked: cmips -D SYS_EXIT=n sets a constant; GNU as has no subi, so sub M, I also gets a Linux template. Built by Muhammad Khiry. Handoff: &quot;...so the output is correct, but it&#x27;s full of waste. Noran will show where it comes from.&quot;"
},
{
"img": "slides/p-044.png",
"frame": 8,
"number": 8,
"backup": false,
"speaker": "Mohamed Emad",
"note": "Same program, two systems: MARS, and real Linux on MIPS (QEMU runs the Linux kernel&#x27;s system calls). Click 1: a constant with a value per target; no target= is the default. Click 2: a template uses it as %SYS_EXIT. Click 3: a template only for Linux; one that names the target wins, and on Linux exit also sets the exit status in $a0. Clicks 4 and 5: the same line on each machine; the rest of the program is the same MIPS. Click 6: print_int calls a helper on Linux (rt/linux/print_int.s) that divides by 10 and writes the digits. Same idea as x86: the program stays, the layer underneath changes. If asked: cmips -D SYS_EXIT=n sets a constant; GNU as has no subi, so sub M, I also gets a Linux template. Built by Muhammad Khiry. Handoff: &quot;...so the output is correct, but it&#x27;s full of waste. Noran will show where it comes from.&quot;"
},
{
"img": "slides/p-045.png",
"frame": 9,
"number": 9,
"backup": false,
"speaker": "Noran Salm",
"note": "Click by click: the mov becomes a store; the add starts with a load of the same address (highlighted); the value is still in $t3, so the load is waste; replace it with a move. This is why every compiler has a cleanup pass after a simple code generator: a peephole optimizer (Davidson and Fraser, 1980)."
},
{
"img": "slides/p-046.png",
"frame": 9,
"number": 9,
"backup": false,
"speaker": "Noran Salm",
"note": "Click by click: the mov becomes a store; the add starts with a load of the same address (highlighted); the value is still in $t3, so the load is waste; replace it with a move. This is why every compiler has a cleanup pass after a simple code generator: a peephole optimizer (Davidson and Fraser, 1980)."
},
{
"img": "slides/p-047.png",
"frame": 9,
"number": 9,
"backup": false,
"speaker": "Noran Salm",
"note": "Click by click: the mov becomes a store; the add starts with a load of the same address (highlighted); the value is still in $t3, so the load is waste; replace it with a move. This is why every compiler has a cleanup pass after a simple code generator: a peephole optimizer (Davidson and Fraser, 1980)."
},
{
"img": "slides/p-048.png",
"frame": 9,
"number": 9,
"backup": false,
"speaker": "Noran Salm",
"note": "Click by click: the mov becomes a store; the add starts with a load of the same address (highlighted); the value is still in $t3, so the load is waste; replace it with a move. This is why every compiler has a cleanup pass after a simple code generator: a peephole optimizer (Davidson and Fraser, 1980)."
},
{
"img": "slides/p-049.png",
"frame": 9,
"number": 9,
"backup": false,
"speaker": "Noran Salm",
"note": "Click by click: the mov becomes a store; the add starts with a load of the same address (highlighted); the value is still in $t3, so the load is waste; replace it with a move. This is why every compiler has a cleanup pass after a simple code generator: a peephole optimizer (Davidson and Fraser, 1980)."
},
{
"img": "slides/p-050.png",
"frame": 9,
"number": 9,
"backup": false,
"speaker": "Noran Salm",
"note": "Click by click: the mov becomes a store; the add starts with a load of the same address (highlighted); the value is still in $t3, so the load is waste; replace it with a move. This is why every compiler has a cleanup pass after a simple code generator: a peephole optimizer (Davidson and Fraser, 1980)."
},
{
"img": "slides/p-051.png",
"frame": 10,
"number": 10,
"backup": false,
"speaker": "Noran Salm",
"note": "The optimizer reads the MIPS lines and splits them into basic blocks: code that runs top to bottom, with no jump into or out of the middle. Inside a block it can trust what it learned earlier. It applies every rule; one change often makes another possible, so it repeats until nothing changes, then writes the file. A second run changes nothing."
},
{
"img": "slides/p-052.png",
"frame": 10,
"number": 10,
"backup": false,
"speaker": "Noran Salm",
"note": "The optimizer reads the MIPS lines and splits them into basic blocks: code that runs top to bottom, with no jump into or out of the middle. Inside a block it can trust what it learned earlier. It applies every rule; one change often makes another possible, so it repeats until nothing changes, then writes the file. A second run changes nothing."
},
{
"img": "slides/p-053.png",
"frame": 10,
"number": 10,
"backup": false,
"speaker": "Noran Salm",
"note": "The optimizer reads the MIPS lines and splits them into basic blocks: code that runs top to bottom, with no jump into or out of the middle. Inside a block it can trust what it learned earlier. It applies every rule; one change often makes another possible, so it repeats until nothing changes, then writes the file. A second run changes nothing."
},
{
"img": "slides/p-054.png",
"frame": 10,
"number": 10,
"backup": false,
"speaker": "Noran Salm",
"note": "The optimizer reads the MIPS lines and splits them into basic blocks: code that runs top to bottom, with no jump into or out of the middle. Inside a block it can trust what it learned earlier. It applies every rule; one change often makes another possible, so it repeats until nothing changes, then writes the file. A second run changes nothing."
},
{
"img": "slides/p-055.png",
"frame": 10,
"number": 10,
"backup": false,
"speaker": "Noran Salm",
"note": "The optimizer reads the MIPS lines and splits them into basic blocks: code that runs top to bottom, with no jump into or out of the middle. Inside a block it can trust what it learned earlier. It applies every rule; one change often makes another possible, so it repeats until nothing changes, then writes the file. A second run changes nothing."
},
{
"img": "slides/p-056.png",
"frame": 11,
"number": 11,
"backup": false,
"speaker": "Noran Salm",
"note": "One click per line. The table maps a memory address to the register known to hold its value. A safe store adds a mapping. A load uses an existing mapping for forwarding, or creates a new mapping if the value is not already known. Writing to a register invalidates mappings that depend on it. A call, return, syscall, or unsafe memory store clears the entire table because previous memory assumptions may no longer be valid. Next: &quot;...that&#x27;s one rule. Here are the others, and the loop that runs them.&quot;"
},
{
"img": "slides/p-057.png",
"frame": 11,
"number": 11,
"backup": false,
"speaker": "Noran Salm",
"note": "One click per line. The table maps a memory address to the register known to hold its value. A safe store adds a mapping. A load uses an existing mapping for forwarding, or creates a new mapping if the value is not already known. Writing to a register invalidates mappings that depend on it. A call, return, syscall, or unsafe memory store clears the entire table because previous memory assumptions may no longer be valid. Next: &quot;...that&#x27;s one rule. Here are the others, and the loop that runs them.&quot;"
},
{
"img": "slides/p-058.png",
"frame": 11,
"number": 11,
"backup": false,
"speaker": "Noran Salm",
"note": "One click per line. The table maps a memory address to the register known to hold its value. A safe store adds a mapping. A load uses an existing mapping for forwarding, or creates a new mapping if the value is not already known. Writing to a register invalidates mappings that depend on it. A call, return, syscall, or unsafe memory store clears the entire table because previous memory assumptions may no longer be valid. Next: &quot;...that&#x27;s one rule. Here are the others, and the loop that runs them.&quot;"
},
{
"img": "slides/p-059.png",
"frame": 11,
"number": 11,
"backup": false,
"speaker": "Noran Salm",
"note": "One click per line. The table maps a memory address to the register known to hold its value. A safe store adds a mapping. A load uses an existing mapping for forwarding, or creates a new mapping if the value is not already known. Writing to a register invalidates mappings that depend on it. A call, return, syscall, or unsafe memory store clears the entire table because previous memory assumptions may no longer be valid. Next: &quot;...that&#x27;s one rule. Here are the others, and the loop that runs them.&quot;"
},
{
"img": "slides/p-060.png",
"frame": 11,
"number": 11,
"backup": false,
"speaker": "Noran Salm",
"note": "One click per line. The table maps a memory address to the register known to hold its value. A safe store adds a mapping. A load uses an existing mapping for forwarding, or creates a new mapping if the value is not already known. Writing to a register invalidates mappings that depend on it. A call, return, syscall, or unsafe memory store clears the entire table because previous memory assumptions may no longer be valid. Next: &quot;...that&#x27;s one rule. Here are the others, and the loop that runs them.&quot;"
},
{
"img": "slides/p-061.png",
"frame": 11,
"number": 11,
"backup": false,
"speaker": "Noran Salm",
"note": "One click per line. The table maps a memory address to the register known to hold its value. A safe store adds a mapping. A load uses an existing mapping for forwarding, or creates a new mapping if the value is not already known. Writing to a register invalidates mappings that depend on it. A call, return, syscall, or unsafe memory store clears the entire table because previous memory assumptions may no longer be valid. Next: &quot;...that&#x27;s one rule. Here are the others, and the loop that runs them.&quot;"
},
{
"img": "slides/p-062.png",
"frame": 12,
"number": 12,
"backup": false,
"speaker": "Noran Salm",
"note": "Four groups, one click each: memory, stack, arithmetic, jumps. Each rule has a switch: -fno-&lt;rule&gt;. The first three cut memory traffic; the rest are small clean-ups. Running the optimizer twice must change nothing."
},
{
"img": "slides/p-063.png",
"frame": 12,
"number": 12,
"backup": false,
"speaker": "Noran Salm",
"note": "Four groups, one click each: memory, stack, arithmetic, jumps. Each rule has a switch: -fno-&lt;rule&gt;. The first three cut memory traffic; the rest are small clean-ups. Running the optimizer twice must change nothing."
},
{
"img": "slides/p-064.png",
"frame": 12,
"number": 12,
"backup": false,
"speaker": "Noran Salm",
"note": "Four groups, one click each: memory, stack, arithmetic, jumps. Each rule has a switch: -fno-&lt;rule&gt;. The first three cut memory traffic; the rest are small clean-ups. Running the optimizer twice must change nothing."
},
{
"img": "slides/p-065.png",
"frame": 12,
"number": 12,
"backup": false,
"speaker": "Noran Salm",
"note": "Four groups, one click each: memory, stack, arithmetic, jumps. Each rule has a switch: -fno-&lt;rule&gt;. The first three cut memory traffic; the rest are small clean-ups. Running the optimizer twice must change nothing."
},
{
"img": "slides/p-066.png",
"frame": 12,
"number": 12,
"backup": false,
"speaker": "Noran Salm",
"note": "Four groups, one click each: memory, stack, arithmetic, jumps. Each rule has a switch: -fno-&lt;rule&gt;. The first three cut memory traffic; the rest are small clean-ups. Running the optimizer twice must change nothing."
},
{
"img": "slides/p-067.png",
"frame": 13,
"number": 13,
"backup": false,
"speaker": "Noran Salm",
"note": "All numbers from tests/programs/opt_heavy, measured in MARS. fold wins because the prime loop steps by 2 (inc, inc), and that loop runs 1001 times. reload saves 1 and dead-scratch 0 here: dead-scratch needs copy propagation to fire on normal code. A second -O1 run changes nothing. Handoff: &quot;...that&#x27;s the machinery. Mohamed will show the instructions it runs on.&quot;"
},
{
"img": "slides/p-068.png",
"frame": 14,
"number": 14,
"backup": false,
"speaker": "Mohamed Ramadan",
"note": "Counts are for the simplest operand forms; a label operand in lw/sw costs 2 real instructions in MARS. Counts checked against the templates in PRs #14, #16, #22, #23. Next: two groups up close, compare and jump, then floating point next to integer."
},
{
"img": "slides/p-069.png",
"frame": 15,
"number": 15,
"backup": false,
"speaker": "Mohamed Ramadan",
"note": "One click per step: the two lines; cmp becomes one subu into $t8; jl becomes one branch on $t8; a worked example; the full jump table. $t8 is reserved for the tool, so user code can&#x27;t break it by accident. Next: &quot;...floats work the same way, with their own registers.&quot;"
},
{
"img": "slides/p-070.png",
"frame": 15,
"number": 15,
"backup": false,
"speaker": "Mohamed Ramadan",
"note": "One click per step: the two lines; cmp becomes one subu into $t8; jl becomes one branch on $t8; a worked example; the full jump table. $t8 is reserved for the tool, so user code can&#x27;t break it by accident. Next: &quot;...floats work the same way, with their own registers.&quot;"
},
{
"img": "slides/p-071.png",
"frame": 15,
"number": 15,
"backup": false,
"speaker": "Mohamed Ramadan",
"note": "One click per step: the two lines; cmp becomes one subu into $t8; jl becomes one branch on $t8; a worked example; the full jump table. $t8 is reserved for the tool, so user code can&#x27;t break it by accident. Next: &quot;...floats work the same way, with their own registers.&quot;"
},
{
"img": "slides/p-072.png",
"frame": 15,
"number": 15,
"backup": false,
"speaker": "Mohamed Ramadan",
"note": "One click per step: the two lines; cmp becomes one subu into $t8; jl becomes one branch on $t8; a worked example; the full jump table. $t8 is reserved for the tool, so user code can&#x27;t break it by accident. Next: &quot;...floats work the same way, with their own registers.&quot;"
},
{
"img": "slides/p-073.png",
"frame": 15,
"number": 15,
"backup": false,
"speaker": "Mohamed Ramadan",
"note": "One click per step: the two lines; cmp becomes one subu into $t8; jl becomes one branch on $t8; a worked example; the full jump table. $t8 is reserved for the tool, so user code can&#x27;t break it by accident. Next: &quot;...floats work the same way, with their own registers.&quot;"
},
{
"img": "slides/p-074.png",
"frame": 15,
"number": 15,
"backup": false,
"speaker": "Mohamed Ramadan",
"note": "One click per step: the two lines; cmp becomes one subu into $t8; jl becomes one branch on $t8; a worked example; the full jump table. $t8 is reserved for the tool, so user code can&#x27;t break it by accident. Next: &quot;...floats work the same way, with their own registers.&quot;"
},
{
"img": "slides/p-075.png",
"frame": 16,
"number": 16,
"backup": false,
"speaker": "Mohamed Ramadan",
"note": "One row per click. Floats have their own 32 registers in coprocessor 1, and their own scratch register $f30 (like $t9 for integers). Adding from memory looks the same: one load, one add. Compare is the interesting row: for integers we had to invent a flag ($t8), but the FPU already has one: c.lt.s sets it and bc1t reads it, exactly like x86 cmp and jl. A float constant costs 3 instructions because MIPS has no immediate floats. And sin has no instruction at all, so it calls a helper. Next slide: how that helper computes sin."
},
{
"img": "slides/p-076.png",
"frame": 16,
"number": 16,
"backup": false,
"speaker": "Mohamed Ramadan",
"note": "One row per click. Floats have their own 32 registers in coprocessor 1, and their own scratch register $f30 (like $t9 for integers). Adding from memory looks the same: one load, one add. Compare is the interesting row: for integers we had to invent a flag ($t8), but the FPU already has one: c.lt.s sets it and bc1t reads it, exactly like x86 cmp and jl. A float constant costs 3 instructions because MIPS has no immediate floats. And sin has no instruction at all, so it calls a helper. Next slide: how that helper computes sin."
},
{
"img": "slides/p-077.png",
"frame": 16,
"number": 16,
"backup": false,
"speaker": "Mohamed Ramadan",
"note": "One row per click. Floats have their own 32 registers in coprocessor 1, and their own scratch register $f30 (like $t9 for integers). Adding from memory looks the same: one load, one add. Compare is the interesting row: for integers we had to invent a flag ($t8), but the FPU already has one: c.lt.s sets it and bc1t reads it, exactly like x86 cmp and jl. A float constant costs 3 instructions because MIPS has no immediate floats. And sin has no instruction at all, so it calls a helper. Next slide: how that helper computes sin."
},
{
"img": "slides/p-078.png",
"frame": 16,
"number": 16,
"backup": false,
"speaker": "Mohamed Ramadan",
"note": "One row per click. Floats have their own 32 registers in coprocessor 1, and their own scratch register $f30 (like $t9 for integers). Adding from memory looks the same: one load, one add. Compare is the interesting row: for integers we had to invent a flag ($t8), but the FPU already has one: c.lt.s sets it and bc1t reads it, exactly like x86 cmp and jl. A float constant costs 3 instructions because MIPS has no immediate floats. And sin has no instruction at all, so it calls a helper. Next slide: how that helper computes sin."
},
{
"img": "slides/p-079.png",
"frame": 16,
"number": 16,
"backup": false,
"speaker": "Mohamed Ramadan",
"note": "One row per click. Floats have their own 32 registers in coprocessor 1, and their own scratch register $f30 (like $t9 for integers). Adding from memory looks the same: one load, one add. Compare is the interesting row: for integers we had to invent a flag ($t8), but the FPU already has one: c.lt.s sets it and bc1t reads it, exactly like x86 cmp and jl. A float constant costs 3 instructions because MIPS has no immediate floats. And sin has no instruction at all, so it calls a helper. Next slide: how that helper computes sin."
},
{
"img": "slides/p-080.png",
"frame": 17,
"number": 17,
"backup": false,
"speaker": "Mohamed Ramadan",
"note": "Walk x = 10 through the three steps, one click each. Step 2 uses -pi - x because -2.566 is below -pi/2 (above pi/2 it would be pi - x). x87 had fsin as one instruction: a textbook CISC example. The numbers are measured in MARS on 4000 points against numpy. These are the helpers in PR #23. Next: how we found the coefficients."
},
{
"img": "slides/p-081.png",
"frame": 17,
"number": 17,
"backup": false,
"speaker": "Mohamed Ramadan",
"note": "Walk x = 10 through the three steps, one click each. Step 2 uses -pi - x because -2.566 is below -pi/2 (above pi/2 it would be pi - x). x87 had fsin as one instruction: a textbook CISC example. The numbers are measured in MARS on 4000 points against numpy. These are the helpers in PR #23. Next: how we found the coefficients."
},
{
"img": "slides/p-082.png",
"frame": 17,
"number": 17,
"backup": false,
"speaker": "Mohamed Ramadan",
"note": "Walk x = 10 through the three steps, one click each. Step 2 uses -pi - x because -2.566 is below -pi/2 (above pi/2 it would be pi - x). x87 had fsin as one instruction: a textbook CISC example. The numbers are measured in MARS on 4000 points against numpy. These are the helpers in PR #23. Next: how we found the coefficients."
},
{
"img": "slides/p-083.png",
"frame": 17,
"number": 17,
"backup": false,
"speaker": "Mohamed Ramadan",
"note": "Walk x = 10 through the three steps, one click each. Step 2 uses -pi - x because -2.566 is below -pi/2 (above pi/2 it would be pi - x). x87 had fsin as one instruction: a textbook CISC example. The numbers are measured in MARS on 4000 points against numpy. These are the helpers in PR #23. Next: how we found the coefficients."
},
{
"img": "slides/p-084.png",
"frame": 17,
"number": 17,
"backup": false,
"speaker": "Mohamed Ramadan",
"note": "Walk x = 10 through the three steps, one click each. Step 2 uses -pi - x because -2.566 is below -pi/2 (above pi/2 it would be pi - x). x87 had fsin as one instruction: a textbook CISC example. The numbers are measured in MARS on 4000 points against numpy. These are the helpers in PR #23. Next: how we found the coefficients."
},
{
"img": "slides/p-085.png",
"frame": 17,
"number": 17,
"backup": false,
"speaker": "Mohamed Ramadan",
"note": "Walk x = 10 through the three steps, one click each. Step 2 uses -pi - x because -2.566 is below -pi/2 (above pi/2 it would be pi - x). x87 had fsin as one instruction: a textbook CISC example. The numbers are measured in MARS on 4000 points against numpy. These are the helpers in PR #23. Next: how we found the coefficients."
},
{
"img": "slides/p-086.png",
"frame": 18,
"number": 18,
"backup": false,
"speaker": "Mohamed Ramadan",
"note": "Both graphs show how far the polynomial is from the real sin, on [0, pi/2]. Click 1: Taylor is built to be perfect at 0, so its error is almost zero at the start and all of it piles up at pi/2. Click 2: the method is called minimax: it changes the coefficients a tiny bit (for example -0.16666667 becomes -0.16666660) so the error goes up and down evenly; no bump is bigger than the others. Click 3: the same 5 multiplies and 4 adds, 570 times less error, below one float step. (That is the polynomial alone; once the math runs in single floats, rounding adds about 1e-7, so the final result is about 25 times more accurate than Taylor.) Sollya is only the tool we used to compute them (free software made for exactly this). If asked how it works: Remez&#x27;s method: pick a few points, choose coefficients so the error there is +E, -E, +E..., move the points to where the error is really highest, repeat until all bumps are equal (4 rounds for our sin). Chebyshev proved that equal bumps is the best possible. fpminimax also keeps each coefficient a single float. Command in rt/sin.s. exp: same method, 9.2e-8. Handoff: &quot;...so how much work does one line hide? Mohamed has the answer.&quot;"
},
{
"img": "slides/p-087.png",
"frame": 18,
"number": 18,
"backup": false,
"speaker": "Mohamed Ramadan",
"note": "Both graphs show how far the polynomial is from the real sin, on [0, pi/2]. Click 1: Taylor is built to be perfect at 0, so its error is almost zero at the start and all of it piles up at pi/2. Click 2: the method is called minimax: it changes the coefficients a tiny bit (for example -0.16666667 becomes -0.16666660) so the error goes up and down evenly; no bump is bigger than the others. Click 3: the same 5 multiplies and 4 adds, 570 times less error, below one float step. (That is the polynomial alone; once the math runs in single floats, rounding adds about 1e-7, so the final result is about 25 times more accurate than Taylor.) Sollya is only the tool we used to compute them (free software made for exactly this). If asked how it works: Remez&#x27;s method: pick a few points, choose coefficients so the error there is +E, -E, +E..., move the points to where the error is really highest, repeat until all bumps are equal (4 rounds for our sin). Chebyshev proved that equal bumps is the best possible. fpminimax also keeps each coefficient a single float. Command in rt/sin.s. exp: same method, 9.2e-8. Handoff: &quot;...so how much work does one line hide? Mohamed has the answer.&quot;"
},
{
"img": "slides/p-088.png",
"frame": 18,
"number": 18,
"backup": false,
"speaker": "Mohamed Ramadan",
"note": "Both graphs show how far the polynomial is from the real sin, on [0, pi/2]. Click 1: Taylor is built to be perfect at 0, so its error is almost zero at the start and all of it piles up at pi/2. Click 2: the method is called minimax: it changes the coefficients a tiny bit (for example -0.16666667 becomes -0.16666660) so the error goes up and down evenly; no bump is bigger than the others. Click 3: the same 5 multiplies and 4 adds, 570 times less error, below one float step. (That is the polynomial alone; once the math runs in single floats, rounding adds about 1e-7, so the final result is about 25 times more accurate than Taylor.) Sollya is only the tool we used to compute them (free software made for exactly this). If asked how it works: Remez&#x27;s method: pick a few points, choose coefficients so the error there is +E, -E, +E..., move the points to where the error is really highest, repeat until all bumps are equal (4 rounds for our sin). Chebyshev proved that equal bumps is the best possible. fpminimax also keeps each coefficient a single float. Command in rt/sin.s. exp: same method, 9.2e-8. Handoff: &quot;...so how much work does one line hide? Mohamed has the answer.&quot;"
},
{
"img": "slides/p-089.png",
"frame": 19,
"number": 19,
"backup": false,
"speaker": "Mohamed Emad",
"note": "Back to the opening question, now with numbers. fsin: the template is 7 instructions and the helper 58 (53 to 55 run per call). The work moves into the decoder (x86) or into cmips (us). Table: lines with an instruction; CISC code size from our size model (like x86 encoding), MIPS size = 4 bytes per instruction MARS assembles; executed = MARS ic. CISC style is half the code, but runs 23 to 27% more instructions. That is why x86 keeps the CISC instructions for the programmer but splits them into simple steps inside the chip. If asked &quot;so hand-written MIPS is better?&quot;: faster, yes (fewer instructions run); smaller, no. Why it runs fewer: a template is generic, so add sum, $t2 loads sum, adds and stores it back every time it runs. A person keeps sum in a register for the whole loop and stores it once at the end. -O1 removes some of this (a store then a load of the same address), but it cannot plan across a whole loop like a person. This is not a weakness of the tool: it is the CISC/RISC trade-off itself."
},
{
"img": "slides/p-090.png",
"frame": 19,
"number": 19,
"backup": false,
"speaker": "Mohamed Emad",
"note": "Back to the opening question, now with numbers. fsin: the template is 7 instructions and the helper 58 (53 to 55 run per call). The work moves into the decoder (x86) or into cmips (us). Table: lines with an instruction; CISC code size from our size model (like x86 encoding), MIPS size = 4 bytes per instruction MARS assembles; executed = MARS ic. CISC style is half the code, but runs 23 to 27% more instructions. That is why x86 keeps the CISC instructions for the programmer but splits them into simple steps inside the chip. If asked &quot;so hand-written MIPS is better?&quot;: faster, yes (fewer instructions run); smaller, no. Why it runs fewer: a template is generic, so add sum, $t2 loads sum, adds and stores it back every time it runs. A person keeps sum in a register for the whole loop and stores it once at the end. -O1 removes some of this (a store then a load of the same address), but it cannot plan across a whole loop like a person. This is not a weakness of the tool: it is the CISC/RISC trade-off itself."
},
{
"img": "slides/p-091.png",
"frame": 19,
"number": 19,
"backup": false,
"speaker": "Mohamed Emad",
"note": "Back to the opening question, now with numbers. fsin: the template is 7 instructions and the helper 58 (53 to 55 run per call). The work moves into the decoder (x86) or into cmips (us). Table: lines with an instruction; CISC code size from our size model (like x86 encoding), MIPS size = 4 bytes per instruction MARS assembles; executed = MARS ic. CISC style is half the code, but runs 23 to 27% more instructions. That is why x86 keeps the CISC instructions for the programmer but splits them into simple steps inside the chip. If asked &quot;so hand-written MIPS is better?&quot;: faster, yes (fewer instructions run); smaller, no. Why it runs fewer: a template is generic, so add sum, $t2 loads sum, adds and stores it back every time it runs. A person keeps sum in a register for the whole loop and stores it once at the end. -O1 removes some of this (a store then a load of the same address), but it cannot plan across a whole loop like a person. This is not a weakness of the tool: it is the CISC/RISC trade-off itself."
},
{
"img": "slides/p-092.png",
"frame": 19,
"number": 19,
"backup": false,
"speaker": "Mohamed Emad",
"note": "Back to the opening question, now with numbers. fsin: the template is 7 instructions and the helper 58 (53 to 55 run per call). The work moves into the decoder (x86) or into cmips (us). Table: lines with an instruction; CISC code size from our size model (like x86 encoding), MIPS size = 4 bytes per instruction MARS assembles; executed = MARS ic. CISC style is half the code, but runs 23 to 27% more instructions. That is why x86 keeps the CISC instructions for the programmer but splits them into simple steps inside the chip. If asked &quot;so hand-written MIPS is better?&quot;: faster, yes (fewer instructions run); smaller, no. Why it runs fewer: a template is generic, so add sum, $t2 loads sum, adds and stores it back every time it runs. A person keeps sum in a register for the whole loop and stores it once at the end. -O1 removes some of this (a store then a load of the same address), but it cannot plan across a whole loop like a person. This is not a weakness of the tool: it is the CISC/RISC trade-off itself."
},
{
"img": "slides/p-093.png",
"frame": 19,
"number": 19,
"backup": false,
"speaker": "Mohamed Emad",
"note": "Back to the opening question, now with numbers. fsin: the template is 7 instructions and the helper 58 (53 to 55 run per call). The work moves into the decoder (x86) or into cmips (us). Table: lines with an instruction; CISC code size from our size model (like x86 encoding), MIPS size = 4 bytes per instruction MARS assembles; executed = MARS ic. CISC style is half the code, but runs 23 to 27% more instructions. That is why x86 keeps the CISC instructions for the programmer but splits them into simple steps inside the chip. If asked &quot;so hand-written MIPS is better?&quot;: faster, yes (fewer instructions run); smaller, no. Why it runs fewer: a template is generic, so add sum, $t2 loads sum, adds and stores it back every time it runs. A person keeps sum in a register for the whole loop and stores it once at the end. -O1 removes some of this (a store then a load of the same address), but it cannot plan across a whole loop like a person. This is not a weakness of the tool: it is the CISC/RISC trade-off itself."
},
{
"img": "slides/p-094.png",
"frame": 19,
"number": 19,
"backup": false,
"speaker": "Mohamed Emad",
"note": "Back to the opening question, now with numbers. fsin: the template is 7 instructions and the helper 58 (53 to 55 run per call). The work moves into the decoder (x86) or into cmips (us). Table: lines with an instruction; CISC code size from our size model (like x86 encoding), MIPS size = 4 bytes per instruction MARS assembles; executed = MARS ic. CISC style is half the code, but runs 23 to 27% more instructions. That is why x86 keeps the CISC instructions for the programmer but splits them into simple steps inside the chip. If asked &quot;so hand-written MIPS is better?&quot;: faster, yes (fewer instructions run); smaller, no. Why it runs fewer: a template is generic, so add sum, $t2 loads sum, adds and stores it back every time it runs. A person keeps sum in a register for the whole loop and stores it once at the end. -O1 removes some of this (a store then a load of the same address), but it cannot plan across a whole loop like a person. This is not a weakness of the tool: it is the CISC/RISC trade-off itself."
},
{
"img": "slides/p-095.png",
"frame": 20,
"number": 20,
"backup": false,
"speaker": "Mohamed Emad",
"note": "Everything from the talk on one small program. Pass 1 loads the library and our own .inst double (double a word in memory); pass 2 picks a template for each line by its kinds: add MI, double M (ours), mov RM, print_int R, exit. At -O0 that is 17 MIPS instructions. -O1: line 12 loads count right after line 11 stored it, so the load goes (it would be move $t9, $t9, a no-op), and line 13&#x27;s load becomes a move. 17 becomes 14, same output: (10 + 5) * 2 = 30. Our own template is optimized like the library ones. print_int and exit are shortened with &quot;/&quot; to fit. If there is time, run it live (commands in the backup slides)."
},
{
"img": "slides/p-096.png",
"frame": 20,
"number": 20,
"backup": false,
"speaker": "Mohamed Emad",
"note": "Everything from the talk on one small program. Pass 1 loads the library and our own .inst double (double a word in memory); pass 2 picks a template for each line by its kinds: add MI, double M (ours), mov RM, print_int R, exit. At -O0 that is 17 MIPS instructions. -O1: line 12 loads count right after line 11 stored it, so the load goes (it would be move $t9, $t9, a no-op), and line 13&#x27;s load becomes a move. 17 becomes 14, same output: (10 + 5) * 2 = 30. Our own template is optimized like the library ones. print_int and exit are shortened with &quot;/&quot; to fit. If there is time, run it live (commands in the backup slides)."
},
{
"img": "slides/p-097.png",
"frame": 20,
"number": 20,
"backup": false,
"speaker": "Mohamed Emad",
"note": "Everything from the talk on one small program. Pass 1 loads the library and our own .inst double (double a word in memory); pass 2 picks a template for each line by its kinds: add MI, double M (ours), mov RM, print_int R, exit. At -O0 that is 17 MIPS instructions. -O1: line 12 loads count right after line 11 stored it, so the load goes (it would be move $t9, $t9, a no-op), and line 13&#x27;s load becomes a move. 17 becomes 14, same output: (10 + 5) * 2 = 30. Our own template is optimized like the library ones. print_int and exit are shortened with &quot;/&quot; to fit. If there is time, run it live (commands in the backup slides)."
},
{
"img": "slides/p-098.png",
"frame": 21,
"number": 21,
"backup": false,
"speaker": "Mohamed Emad",
"note": ""
},
{
"img": "slides/p-099.png",
"frame": 22,
"number": 21,
"backup": false,
"speaker": "Mohamed Emad",
"note": ""
},
{
"img": "slides/p-100.png",
"frame": 23,
"number": 22,
"backup": true,
"speaker": "Backup",
"note": ""
},
{
"img": "slides/p-101.png",
"frame": 24,
"number": 23,
"backup": true,
"speaker": "Backup",
"note": ""
},
{
"img": "slides/p-102.png",
"frame": 25,
"number": 24,
"backup": true,
"speaker": "Backup",
"note": ""
},
{
"img": "slides/p-103.png",
"frame": 26,
"number": 25,
"backup": true,
"speaker": "Backup",
"note": ""
},
{
"img": "slides/p-104.png",
"frame": 27,
"number": 26,
"backup": true,
"speaker": "Backup",
"note": "Next: &quot;...and a template can even depend on the machine.&quot; All errors on this slide are real MARS 4.5 output. A macro is chosen by its name and the number of operands only, never by kind: with two 2-operand macros of one name, MARS uses the last one. And it pastes the operand text as is, so the x86 memory forms reach the assembler unchanged and fail."
},
{
"img": "slides/p-105.png",
"frame": 28,
"number": 27,
"backup": true,
"speaker": "Backup",
"note": "The size model was checked against MARS&#x27;s own dump; subi surprised us (2 instructions). Handoff: &quot;...so the output is correct, but it&#x27;s full of waste. Noran will show where it comes from.&quot;"
},
{
"img": "slides/p-106.png",
"frame": 29,
"number": 28,
"backup": true,
"speaker": "Backup",
"note": "The template saves $ra so movs works inside a function."
}
];

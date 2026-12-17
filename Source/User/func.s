
NLL				EQU 	0x3F ; '?'
ERR				EQU 	0x3F ; '?'

				AREA 	func_ro_data, DATA, READONLY
	
morse_table		DCB		NLL, NLL, 'E', 'T', 'I', 'A', 'N', 'M'
				DCB		'S', 'U', 'R', 'W', 'D', 'K', 'G', 'O'
				DCB		'H', 'V', 'F', NLL, 'L', NLL, 'P', 'J'
				DCB		'B', 'X', 'C', 'Y', 'Z', 'Q', NLL, NLL
				DCB		'5', '4', NLL, '3', NLL, NLL, NLL, '2'
				DCB		NLL, NLL, NLL, NLL, NLL, NLL, NLL, '1'
				DCB		'6', NLL, NLL, NLL, NLL, NLL, NLL, NLL
				DCB		'7', NLL, NLL, NLL, '8', NLL, '9', '0'
				

				AREA	func_code, CODE, READONLY
				
				
				EXPORT morse_decode
morse_decode 	PROC
				; r0 : uint8_t code, r1 uint8_t : lenght
				; r0 <- corresponding ascii char uint8_t
				
				; if (length==0) return '?';
				CMP 	r1, #0
				MOVEQ 	r0, #ERR
				BXEQ 	lr
				
				; if (length==0) return '?';
				CMP 	r1, #5
				MOVGT 	r0, #ERR
				BXGT 	lr
				
				; code + 2^len
				MOV 	r2, #1
				LSL 	r2, r2, r1 ; 2^len
				SUB     r3, r2, #1 ; mask to avoid overflow
				AND 	r0, r0, r3 ; mask to avoid overflow
				ADD 	r0, r0, r2 ; found the index!
				
				; looking UP ^
				LDR 	r1, =morse_table
				LDRB	r0, [r0, r1]		
				
				BX lr
				
				ENDP
				ALIGN
				END
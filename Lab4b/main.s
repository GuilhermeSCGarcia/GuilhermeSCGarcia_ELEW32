
	AREA		|.text|, CODE, READONLY, ALIGN=3
		
	THUMB
	PRESERVE8
		
	EXPORT mil_pulsos_assembly     

GPIO_PORTN_DATA_R  EQU 0x40064008    ; Registrador de Dados da Porta N pro pino 1 (LED1)
		
SYST_CSR           EQU 0xE000E010    ; Control and Status Register
SYST_RVR           EQU 0xE000E014    ; Reload Value Register
SYST_CVR           EQU 0xE000E018    ; Current Value Register

mil_pulsos_assembly   PROC
	
	PUSH {R4-R11,LR}
	
	MOV 	R11, #1000
	MOV 	R10, #0
	
	LDR     R0, =GPIO_PORTN_DATA_R   ; endereço do led
	LDR 	R4, =0x00
	LDR 	R5, =0x02

loop_geral

    STR     R5, [R0]                 ; liga o led
	
	STR     R4, [R0]                 ; apaga o led
	
	ADD 	R10, R10, #1
	CMP 	R10, R11
	BLO 	loop_geral
	
	POP {R4-R11, PC}
	
	ENDP
		
	ALIGN
	END
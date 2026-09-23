
	AREA		|.text|, CODE, READONLY, ALIGN=3
		
	THUMB
	PRESERVE8
		
	EXPORT teste     

; Endereços dos Registradores
SYSCTL_RCGCGPIO_R  EQU 0x400FE608    ; Registrador de Clock dos GPIOs
GPIO_PORTN_DIR_R   EQU 0x40064400    ; Direção dos pinos da Porta N (1 = Saída)
GPIO_PORTN_DEN_R   EQU 0x400651C0    ; Habilitação Digital da Porta N
GPIO_PORTN_DATA_R  EQU 0x4006400C    ; Registrador de Dados da Porta N (Máscara para o pino PN1)
		
SYST_CSR           EQU 0xE000E010 ; Control and Status Register
SYST_RVR           EQU 0xE000E014 ; Reload Value Register
SYST_CVR           EQU 0xE000E018 ; Current Value Register
SYST_CALIB         EQU 0xE000E01C

teste   PROC
	
	PUSH {R4-R11,LR}
		
	LDR 	R3, =SYST_CSR
	MOV 	R4, #0x00
	STR 	R4, [R3] ; limpa o valor atual 

	LDR     R0, =GPIO_PORTN_DATA_R ; endereço do led
    MOV     R1, #0x02
    STR     R1, [R0] ; liga o led
	
	LDR 	R3, =SYST_RVR
	LDR 	R4, =359999999
	STR 	R4, [R3] ; programa o valor que vai começar a contagem
	
	LDR 	R3, =SYST_CVR
	MOV 	R4, #0x00
	STR 	R4, [R3] ; limpa o valor atual 
	
	LDR 	R3, =SYST_CSR
	MOV 	R4, #5 ; clock do processador e enable no systick 101
	STR 	R4, [R3]
	
loop
	LDR 	R5, [R3]
	LDR 	R4, =0x00010005 ;se o bit 16 estiver em 1, é porque chegou em zero
	CMP		R5, R4
	BNE     loop
	
	
	LDR     R0, =GPIO_PORTN_DATA_R ; endereço do led
	MOV 	R2, #0x00
	STR 	R2, [R0]
	
	
	LDR 	R3, =SYST_CSR
	MOV 	R4, #0x00
	STR 	R4, [R3] ; limpa o valor atual 

	LDR 	R3, =SYST_RVR
	LDR 	R4, =359999999
	STR 	R4, [R3] ; programa o valor que vai começar a contagem
	
	LDR 	R3, =SYST_CVR
	MOV 	R4, #0x00
	STR 	R4, [R3] ; limpa o valor atual 
	
	LDR 	R3, =SYST_CSR
	MOV 	R4, #5 ; clock do processador e enable no systick 101
	STR 	R4, [R3]
	
loop2
	LDR 	R5, [R3]
	LDR 	R4, =0x00010005 ;se o bit 16 estiver em 1, é porque chegou em zero
	CMP		R5, R4
	BNE     loop2
	
	POP {R4-R11, PC}
	
	ENDP
	
		
		
	ALIGN
	END
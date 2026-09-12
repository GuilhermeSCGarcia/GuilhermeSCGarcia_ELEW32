	PRESERVE8
	THUMB
	
	AREA		|.text|, CODE, READONLY, ALIGN=3
	
	
	EXPORT EightBitHistogram
		
;R0 -> width
;R1 -> height
;R2 -> p_image
;R3 -> p_histogram
;R4 -> tamanho da imagem
;R7 -> i do for
;R8 -> máx do for
;R9 -> 

EightBitHistogram   PROC
		
	PUSH {R4-R9, LR}  			   ;guarda os valores originais dos registradores na pilha para não perder
	
	MUL R4, R0, R1                 

	LDR R5, =65536                 
	CMP R4, R5                     ;compara o tamanho da imagem com 64k
	BLS for1                       ;se for menor ou igual salta	
	MOV R0, #0                     ;se não retorna 0
	POP {R4-R9}
	BX LR 
	
for1
	MOV R7, #0
	MOV R8, #256 
	MOV R9, #0
loop1
	STRH R9, [R3, R7, LSL #1]      ;escreve o R9(0000 0000) no R3 + (i*2)
	ADD R7, R7, #1                 ;i++
	CMP R7, R8
	BLO loop1
	MOV R7, #0
	MOV R8, #0
	
loop2
	LDRB R9, [R2, R7]				;Carrega o conteúdo do endereço (p_image[i]) em R9, a cor daquele pixel 0-255 
	LDRH R8, [R3, R9, LSL #1]       ;Carrega o conteúdo do endereço (p_histogram[R3 + R9(p_image[i])*2]), que tem a contagem de quantos pixels tem daquela cor
	ADD R8, R8, #1					;Quantidade de pixels ++
	ADD R7, R7, #1					;i++, avança de 8 em 8 bits
	STRH R8, [R3, R9, LSL #1]       ;Guarda o valor da contagem novamente no enderço
	CMP R7,R4						;Compara R7 com R4 para ver se terminou o vetor de imagem
	BLO loop2			
	MOV R0, R7   					;Coloca a quantidade de pixels efetivamente processada no iterador
	POP {R4-R9}					    ;Retoma os valores originais dos registradores
	BX LR 
	ENDP
		
	ALIGN
	END
		

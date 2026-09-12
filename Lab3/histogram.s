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
;R8 -> 256
;R9 -> 0 pra colocar no vetor

EightBitHistogram   PROC
		
	PUSH {R4-R9, LR}  			   ;guarda os valores originais dos registradores na pilha para não se perderem
	
	MUL R4, R0, R1                 ;--r4 <= r0 (width) * r1 (height)

	LDR R5, =65536                 ;não sei se cabe de uma vez só
	CMP R4, R5                     ;compara o tamanho com 65536
	BLS for1                       ;se for menor salta	<- mudei aqui para menor ou igual, porque a imagem  pode estar no tamanho limite
	MOV R0, #0                     ;se não retorna 0
	POP {R4-R9}
	BX LR 
for1
	MOV R7, #0
	MOV R8, #256 
	MOV R9, #0
loop1
	STRH R9, [R3, R7, LSL #1]      ;escreve o R9(0000 0000) no R3 + (i*2)
	ADD R7, R7, #1
	CMP R7, R8
	BLO loop1
	MOV R7, #0
	MOV R8, #0
loop2
	LDRB R9, [R2,R7]				;Carrega o conteudo do endereço [p_image + R7(i)] em R9, relacionado com a cor daquele pixel 0-255
	LDRH R8, [R3,R9, LSL #1]        ;Carrega o conteudo do endereço [R3 + 2^R9], que tem a contagem de quantos pixels tem daquela cor na tabela de histograma
	ADD R8, R8, #1					;Soma 1 na contagem de pixel da cor especifica
	ADD R7, R7, #1					;Soma 1 no iterador do endereço, que avança de 8 em 8 bits
	STRH R8, [R3, R9, LSL #1]       ;Guarda o valor da contagem novamente no enderço
	CMP R7,R4						;Compara R7 com R4 para ver se terminou o vetor de imagem
	BLO loop2			
	MOV R0, R7   					;Coloca a quantidade de pixels efetivamente processado no iterador
	POP {R4-R9}					    ;Retoma os valores originais dos registradores
	BX LR 
	ENDP
		
	ALIGN
	END
		

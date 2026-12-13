# Formato USP observado no compilador SGX544

## Estado desta descoberta

O `USP` analisado é um contêiner de saída do compilador UniFlex. O código
userspace observado grava um cabeçalho e registros tipados; outra rotina lê o
buffer, cria estruturas internas e o anexa ao objeto de shader. **Ainda não há
evidência de que os bytes desse contêiner sejam instruções USSE2 executáveis.**
Também não foi encontrado aqui um buffer USP real produzido durante uma
compilação. Os testes desta implementação usam somente entradas sintéticas.

## Proveniência e evidência

| Artefato ou rotina | Observação estática | Confiança |
|---|---|---|
| Onda V972 `libusc.so`, SHA-256 `fe884da58f94aa4ec5cdada726939dcbf299ef81ee3a554c791058bd0c30d187` | `PVRUniFlexCompileToUspBin`, ELF VA `0xe82a4` / Ghidra `0xf82a4`, chama o escritor `FUN_000fce54` duas vezes. A primeira passagem mede bytes; a segunda recebe um buffer do callback de alocação, grava nele e compara o cursor final com a medida. | Alta para o fluxo de duas passagens; não prova execução na GPU. |
| Onda V972 `libusc.so`, mesma identidade | Escritor `FUN_000fce54`, ELF VA `0xece54` / Ghidra `0xfce54`, emite o envelope, o registro inicial e os registros posteriores. Suas chamadas de escrita usam callbacks separados para palavras de 32 bits e de 16 bits. | Alta para larguras e ordem observadas no produtor. |
| P5200 `libusc.so.1.12.2701748`, SHA-256 `7b589130c73fe29fb7b5aa1869103be774130f31d268231976e165d3dc0de82b` | `FUN_00143390`, ELF VA `0x133390` / Ghidra `0x143390`, grava `0x55535020`, versão `0x25`, tamanho `tamanho_total - 12`, marcador `1` e marcador terminal `8`. | Alta para esse produtor DDK 1.12; não transfere automaticamente todo o formato interno ao DDK 1.10. |
| Onda V972 `libGLESv2_POWERVR_SGX544_115.so`, SHA-256 `22bfef07ace7fe54c1595e66f2c757093eb6f415fc30dd4dc3830e9ee589a7be` | `FUN_00052a68`, ELF VA `0x42a68` / Ghidra `0x52a68`, lê cabeçalho, versão, registros e contagens. Para tags 2–7, os callbacks do consumidor permitem recuperar limites: tag 2 usa contagem; tags 3–7 têm extensões fixas. Aceita tag terminal `8` e exige que o cursor final corresponda ao tamanho declarado. | Alta para limites de leitura desse consumidor rev. 115; sem semântica completa dos payloads. |
| Onda `libglslcompiler.so`, SHA-256 `3b7caa8bae31c174769fc472510c4beef8f448b39b791794378c77a7e7516eb0`, e Onda GLESv2 acima | `GLSLCompileToUniflex` chama um adaptador que chama `PVRUniFlexCompileToUspBin`; GLESv2 passa o ponteiro no campo `+0x98` do objeto UniFlex para `FUN_00052a68`. | Alta para essa cadeia estática; upload e execução ainda não localizados. |

As bibliotecas userspace Onda não contêm DWARF nem `.symtab`; os nomes de
funções sem exportação são rótulos gerados pelo Ghidra. Os endereços acima
separam VA do ELF e endereço do Ghidra, cuja importação usa base `+0x10000`.
Os dois DDKs foram mantidos separados: o escritor P5200 confirma o envelope,
enquanto a gramática de registro 1 implementada aqui vem do consumidor Onda.

## Envelope canônico observado

Todos os valores abaixo são lidos ou escritos como little-endian nos artefatos
analisados.

| Offset | Largura | Conteúdo bruto observado |
|---:|---:|---|
| `0x00` | 4 | Marcador `0x55535020` emitido pelo escritor P5200. |
| `0x04` | 4 | Versão `0x25`. |
| `0x08` | 4 | Tamanho total menos 12 bytes. O consumidor compara esse valor com os bytes desde o offset `0x0c` até o fim, incluindo o marcador terminal. |
| `0x0c` | 4 | Tag inicial `1`. |

O consumidor Onda também seleciona outra tabela de callbacks se o primeiro
dword for `0x00000055`. O significado e a codificação dessa variante não
foram determinados; a ferramenta atual não a decodifica.

## Registro 1: região fixa e contagens

Depois da tag em `0x0c`, o consumidor lê 124 bytes fixos, de `0x10` até
`0x8b`. Não há nomes semânticos atribuídos à maioria dos campos. Os offsets
abaixo são absolutos no buffer:

| Offset | Largura | Uso confirmado pelo consumidor |
|---:|---:|---|
| `0x10` | 4 | Dword bruto que habilita a leitura de um bitmap adicional somente quando vale `1`. |
| `0x28` | 4 | Contagem de dwords seguida por essa quantidade de valores de 32 bits. |
| `0x4e` | 2 | Contagem de registros de 12 bytes, cada qual lido como seis halfwords. |
| `0x50` | 2 | Segunda contagem de registros de 12 bytes lidos como seis halfwords. |
| `0x52` | 4 | Contagem de outro vetor de registros de 12 bytes, também lidos como seis halfwords. |
| `0x56` | 2 | Contagem de registros curtos de 6 bytes, cada qual lido como três halfwords. |
| `0x82` | 2 | Quantidade de bits do bitmap condicional. |
| `0x84` | 2 | Quantidade de bits do bitmap seguinte, sempre consumido. |
| `0x86` | 2 | Quantidade de pares de halfwords, com stride de 4 bytes. |

O consumidor percorre os dados variáveis nesta ordem:

1. dwords contados pelo campo em `0x28`;
2. registros de 12 bytes contados por `0x4e`;
3. registros de 12 bytes contados por `0x52`;
4. registros de 12 bytes contados por `0x50`;
5. registros de 6 bytes contados por `0x56`;
6. bitmap de `ceil(bits/32)` dwords, se o dword em `0x10` vale `1`;
7. bitmap de `ceil(bits/32)` dwords, usando a contagem em `0x84`;
8. pares de halfwords contados pelo campo em `0x86`.

O parser original ainda valida valores internos de alguns registros e usa os
dados para construir objetos de compilação. A ferramenta host atual só valida
limites e tamanhos das regiões acima; ela preserva os campos como dados brutos
e não reproduz todas as validações específicas do vendor.

## Registros seguintes

Depois do registro 1, o consumidor lê tags adicionais até encontrar tag 8.
Os limites abaixo vêm das leituras estáticas do mesmo consumidor rev. 115:

| Tag | Payload que o consumidor percorre | Extensão reconhecida pela ferramenta |
|---:|---|---:|
| 2 | `u16` de contagem, 18 bytes de descriptor bruto, `count` halfwords e `count` pares de dwords | `20 + 10 × count` bytes |
| 3 | Dois dwords e um halfword | 10 bytes |
| 4 | Um halfword | 2 bytes |
| 5 | 1 halfword, 18 bytes de descriptor, 1 dword, 12 halfwords e 8 bytes condicionais | 56 bytes |
| 6 | 18 bytes de descriptor, 1 dword e 26 halfwords | 74 bytes |
| 7 | 20 dwords e 1 halfword | 82 bytes |
| 8 | Marcador terminal, sem payload percorrido | 0 bytes |

`src/usp.c` usa essas extensões para validar o enquadramento e a posição de
cada tag. Os conteúdos de tags 2–7 permanecem opacos: a ferramenta não
interpreta enumerações, valores, vínculos ou semântica de shader. O retorno
`PARTIAL` significa que o contêiner está enquadrado até o fim, mas encontrou
payloads cujo significado não é decodificado.

## Relação com o código do shader

`PVRUniFlexCompileToUspBin` aloca e preenche o buffer USP. No caminho Onda
observado, GLESv2 entrega o buffer ao parser `FUN_00052a68`, que aloca um
objeto host e o guarda no objeto de shader. A rotina analisada copia também
metadados e nomes associados ao resultado do compilador. Esse caminho não
mostra, por si só, uma cópia do USP para o heap USSE, uma chamada de submissão
VDM nem um fetch de instruções pela GPU.

Ainda falta localizar e comprovar a transformação subsequente para código
USSE2 e programas PDS, incluindo limites de instruções, endereços de upload e
relação com o command stream. Até lá, `USP` é tratado como formato serializado
do compilador, não como ISA nem como shader físico executável.

## Ferramenta host

```sh
sgx544-inspect usp caminho/para/arquivo.usp
```

`include/sgx544/usp.h` e `src/usp.c` validam o envelope canônico, o registro 1
e os limites dos registros 2–7. Se houver payloads 2–7, a ferramenta relata
contagens e retorna estado parcial mesmo quando o enquadramento fecha no tag
terminal. Tags desconhecidas, tamanhos inconsistentes e truncamentos são
rejeitados.

Os testes exercitam tamanhos, offsets, marcadores e limites com buffers
sintéticos. Não existe vetor USP real nesta árvore; os testes não validam
compatibilidade com um compilador proprietário nem com a SGX544 física.

## Próximas lacunas

- Interpretar os campos e validar a gramática interna dos payloads 2 a 7 com
  produtor e consumidor correspondentes na mesma revisão do DDK.
- Encontrar um buffer USP gerado por compilação e usar seus bytes como vetor
  independente, respeitando a proveniência do artefato.
- Localizar o caminho que converte as estruturas parseadas em código/payload
  USSE2/PDS e em memória visível à GPU.
- Comparar separadamente as revisões Onda DDK 1.10 e P5200 DDK 1.12.

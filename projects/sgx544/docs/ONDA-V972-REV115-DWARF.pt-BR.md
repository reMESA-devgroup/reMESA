# DWARF do Onda V972 SGX544 rev. 115

Esta nota registra uma segunda implementação SGX544 com DWARF utilizável no
módulo de kernel. O pacote de origem é um espelho de terceiros, não uma imagem
oficial autenticada. O módulo foi extraído para análise local; nenhum binário,
código-fonte proprietário ou banco Ghidra foi incluído no projeto aberto.

## Origem e identificação

| Artefato | Identidade | Uso e limite |
|---|---|---|
| Pacote encontrado em Downloads | `Onda_V972_4.1_LS.zip`, SHA-256 `a2fd64f98c80e4fd0b9bc42591a904221aaa7a34bffd6727999a9c36c96cac83` | Pacote de espelho de terceiros; foi apagado depois da auditoria das bibliotecas, conforme autorização do usuário. A extração temporária do módulo foi mantida para esta análise. |
| Imagem Allwinner embutida | `V972Core4_v3.2.1_v1.img`, SHA-256 `9ddd2283157b23a5573937eb3ef2ee5c1b820ff2e652fbb8e1aff39c1ac811ce` | Contêiner local identificado como A31/Onda; não autentica o pacote nem o firmware completo. |
| Módulo | `pvrsrvkm.ko`, SHA-256 `bc69e7fcab6c6dd2269f9dea13bfda2f9ddd88c871866a089a099a87f07312e6` | ELF32 ARM little-endian relocável, EABI5, Build ID `ec88d2e259b559024fe9b534a2b3a7170cd5d97a`; contém `.symtab` e DWARF. |
| Metadados do módulo | `vermagic=3.3.0 SMP preempt mod_unload modversions ARMv7 p2v8`; licença declarada `Dual MIT/GPL` | Identifica a interface de build, não concede direitos sobre outros arquivos do pacote nem valida a autenticidade do binário. |
| Produto e userspace | `V972 Core4`, Android `4.2.2`; biblioteca `libGLESv2_POWERVR_SGX544_115.so`, build `1.10@2379759` | A revisão 115 coincide com a designação SGX544 observada no P5200, mas o userspace Onda é DDK 1.10, enquanto o P5200 analisado é DDK 1.12. Não se presume ABI ou comportamento idêntico. |

O `llvm-dwarfdump --verify` não encontrou erros nos 42 compilation units do
módulo. O caminho de origem gravado no DWARF foi reduzido aqui a
`lichee/linux-3.3/modules/eurasia_km/...`; o prefixo local com nome de usuário
foi omitido.

## Bibliotecas de userspace sem DWARF

As 12 bibliotecas PowerVR selecionadas no sistema Onda têm `.gnu_debuglink`,
mas não têm `.debug_*` nem `.symtab`. O sistema extraído não contém os arquivos
`.dbg` nomeados por esses links. Isso descreve apenas o conteúdo auditado; não
prova que companheiros externos jamais existiram. A ausência de DWARF nessas
bibliotecas motivou a exclusão do ZIP de Downloads. As cópias de trabalho
temporárias foram usadas para a análise estática comparativa e não são parte
deste projeto.

Hashes das bibliotecas mais relevantes para o retorno ao userspace:

| Biblioteca | SHA-256 | Observação |
|---|---|---|
| `libGLESv2_POWERVR_SGX544_115.so` | `22bfef07ace7fe54c1595e66f2c757093eb6f415fc30dd4dc3830e9ee589a7be` | Build Onda `1.10@2379759`; sem DWARF/symtab. |
| `libusc.so` | `fe884da58f94aa4ec5cdada726939dcbf299ef81ee3a554c791058bd0c30d187` | `.gnu_debuglink` aponta para `libusc.dbg`; companion não encontrado no sistema extraído. |
| `libglslcompiler.so` | `3b7caa8bae31c174769fc472510c4beef8f448b39b791794378c77a7e7516eb0` | Sem DWARF/symtab; pode ainda fornecer código, strings e símbolos dinâmicos para comparação estática. |
| `libsrv_um.so` | `18992d7ea13a12a9051b125328968cbd07011ee6a3d252d5f88a5e31f43b85fa` | Userspace Services; sem DWARF/symtab. |

As bibliotecas não servem como fonte para recuperar tipos DWARF. Ainda podem
ser úteis para comparar strings, símbolos dinâmicos, rotinas de geração e
sequências de instruções ARM entre dois DDKs. Qualquer conclusão dessa análise
deve manter o hash e a revisão de cada arquivo e não importar definições da
SGX535.

## Comparação inicial de helpers `libusc`

Embora as duas bibliotecas estejam stripped, seus símbolos dinâmicos preservam
nomes de helpers UniFlex. Os arquivos comparados são o `libusc.so` ARM do Onda
(hash acima) e o `libusc.so.1.12.2701748` i386 do P5200 (SHA-256
`7b589130c73fe29fb7b5aa1869103be774130f31d268231976e165d3dc0de82b`). A
disassembly ARM foi feita com `llvm-objdump`; o caminho x86 já havia sido
conferido com Ghidra e disassembly independente. Isso compara duas builds de
userspace, não as diferenças do silício.

| Helper/export | Onda DDK 1.10 | P5200 DDK 1.12 | Leitura permitida |
|---|---|---|---|
| `PVRUniFlexInitTextureParameters` | ELF `.text+0xe8694`, 100 bytes; grava 17 dwords até `+0x40` | ELF `.text+0x12ba60`, 130 bytes; grava 18 dwords até `+0x44` | Os primeiros 17 valores são iguais; a word em `+0x44` recebe zero no P5200 e não é escrita pelo helper Onda. O uso/tamanho da estrutura do consumidor ainda precisa ser rastreado. |
| `PVRUniFlexUnpackTextureStateConstantOffset` | ELF `.text+0xe85bc`, 216 bytes; divisor `(p+2)*4` | ELF `.text+0x12b940`, 281 bytes; divisor `p*4+12` | São regras distintas para a mesma exportação. As duas permanecem campos brutos de compiler state; não nomeiam descritores do sampler nem formato de textura. |
| `PVRUniFlexInitInst` | ELF `.text+0xe86f8`; zera 336 bytes a partir do segundo argumento e grava `0xffffffff` no primeiro dword | ELF `.text+0x12baf0`; zera os mesmos 336 bytes e grava `0xffffffff` no primeiro dword | Comportamento estático comum de inicialização de um objeto UniFlex de 0x150 bytes; isso não dá nomes aos campos nem o torna uma instrução de hardware. |
| `PVRUniFlexGetInputInstDesc` | ELF `.text+0xe871c`; aceita índices `0..141`, retorna endereço da tabela com stride de 12 bytes | ELF `.text+0x12bb70`; aceita índices `0..141`, usa o mesmo stride de 12 bytes | As 142 linhas normalizadas coincidem. Um consumidor usa o segundo dword como limite para percorrer registros de 0x28 bytes. |

O código aberto implementa o classificador e o inicializador Onda em funções
separadas (`sgx544_onda_v972_texture_state_offset_unpack()` e
`sgx544_onda_v972_texture_parameters_init()`). Assim, a implementação P5200
não é silenciosamente usada como se as duas builds tivessem o mesmo formato.
Os vetores de host em `test_texture_state.c` diferenciam, por exemplo, o
offset 23 com parâmetro 4: no caminho observado Onda ele cai na classe bruta 5;
no caminho P5200 ele cai na classe bruta 6. Isso valida apenas as rotinas
reconstruídas a partir da disassembly, sem carregar ou executar os binários.

As classes não têm nome arquitetural atribuído. Para parâmetros sem overflow
do divisor, a regra Onda consome os restos até `4*p+7`; a classe 6 que aparece
no último ramo não é alcançada nessa faixa. O P5200 acrescenta outra faixa até
`4*p+11` antes de iniciar o próximo grupo. Os limites são descobertas sobre
essas duas funções compiladas, não propriedades universais da SGX544.

## Tabela de entrada UniFlex: 142 registros comparados

`PVRUniFlexGetInputInstDesc` aceita identificadores até 141 e retorna
`base + id*12`; entradas maiores retornam nulo. Na ARM do Onda, o literal em
ELF `0xe8740` somado ao PC relativo na função produz a base `0x137b64`, dentro
de `.data.rel.ro.local`. No P5200, o thunk de PC e o deslocamento da instrução
em `0x12bb81` produzem a base `0x1adbc0`, também dentro de
`.data.rel.ro.local`. O terceiro dword de cada registro aponta para uma string
em `.rodata`.

O extrator hash-gated
[`uniflex_input_descriptors.py`](../tools/uniflex_input_descriptors.py)
leu 142 registros de cada biblioteca. Resolvendo somente os ponteiros para as
strings, todas as linhas coincidem: os dois primeiros dwords brutos e o nome
associado são iguais em 142/142 casos. Os terceiros dwords brutos diferem como
endereços dentro de imagens distintas. Exemplos observados incluem `ADD`,
`MAD`, `LDGATHER4`, `IF`, `TEXWRITE`, `ATOM_ADD` e `REINTERP`.

O consumidor ARM do Onda em `libglslcompiler.so` chama o getter em
`.text+0x19d48`, testa se o primeiro dword é zero e usa o segundo para limitar
um laço que avança `0x28` bytes por registro, começando no nó em `+0x58`
(`.text+0x19d80–0x19dac`). O consumidor i386 do P5200 faz o mesmo produto
`quantidade*0x28` e percorre registros a partir de `+0x58` após a chamada
relocável em `.text+0x24fae` (`.text+0x24fc2–0x24fff`). Isso demonstra como
word 1 é consumida nesse caminho de compiler input; não nomeia o campo nem
prova que todos os registros sejam operandos de origem.

Esses textos e registros descrevem a interface de instruções de entrada do
UniFlex. Os dois primeiros campos continuam sem interpretação. A tabela não é
uma tabela de opcodes de hardware, não fornece formato de instrução USSE2 e
não revela quais instruções PDS são emitidas. O JSON normalizado foi mantido
fora do código-fonte do projeto. Ghidra 12.1.4 confirmou a
função em `0xf871c` (ELF VA `0xe871c` mais `0x10000`); `llvm-objdump` confirmou
as instruções ARM e a referência PC-relativa.

## Layout do kick de Services

O DWARF declara `_SGX_CCB_KICK_` com tamanho `0x28c`. O extrator
[`sgx544_dwarf_layouts.py`](../tools/sgx544_dwarf_layouts.py) recupera seus
campos e offsets. `IMG_HANDLE`, ponteiros ARM de 32 bits, flags e contagens são
representados pelo parser como palavras little-endian brutas; ele não
desreferencia ponteiros nem tenta impor limites às contagens.

| Offset | Campo DWARF | Tipo/tamanho observado | Interpretação permitida |
|---:|---|---|---|
| `0x000` | `sCommand` | `SGXMKIF_COMMAND`, `0x20` bytes | Registro de software de oito dwords. |
| `0x020` | `hCCBKernelMemInfo` | handle de 32 bits | Handle do objeto de memória do driver. |
| `0x024` | `ui32NumDstSyncObjects` | `u32` | Contagem de sync; objetos apontados não são lidos pelo parser. |
| `0x028` | `hKernelHWSyncListMemInfo` | handle de 32 bits | Handle de memória da lista de sincronização. |
| `0x02c` | `pahDstSyncHandles` | ponteiro de 32 bits | Valor de ponteiro preservado sem desreferência. |
| `0x030`, `0x034` | `ui32NumTAStatusVals`, `ui32Num3DStatusVals` | dois `u32` | Contagens declaradas para as matrizes seguintes. |
| `0x038` | `asTAStatusUpdate[32]` | 32 registros de `0x0c` bytes | Último registro começa em `0x1ac`. |
| `0x1b8` | `as3DStatusUpdate[4]` | 4 registros de `0x0c` bytes | Último registro começa em `0x1dc`. |
| `0x1e8`, `0x1ec` | `bFirstKickOrResume`, `bLastInScene` | `IMG_BOOL`, cada um em palavra de 32 bits | Preservados como valores brutos, sem normalização para booleano. |
| `0x1f0`, `0x1f4` | `ui32CCBOffset`, `ui32NumSrcSyncs` | dois `u32` | Offset do CCB e contagem declarada. |
| `0x1f8` | `ahSrcKernelSyncInfo[32]` | 32 handles de 32 bits | Último handle em `0x274`. |
| `0x278` | `bTADependency` | `IMG_BOOL` em palavra de 32 bits | Mantido como palavra bruta. |
| `0x27c`–`0x288` | `hTA3DSyncInfo`, `hTASyncInfo`, `h3DSyncInfo`, `hDevMemContext` | quatro handles de 32 bits | Handles opacos para o parser. |
| `0x28c` | fim da estrutura | — | Tamanho total confirmado pelo DWARF. |

Cada registro `SGX_INTERNEL_STATUS_UPDATE` mede `0x0c`: `sCtlStatus` ocupa os
primeiros 8 bytes e `hKernelMemInfo` fica em `+8`. `CTL_STATUS` mede 8 bytes,
com `sStatusDevAddr` em `+0` e `ui32StatusValue` em `+4`. A grafia
`INTERNEL` é mantida como aparece no DWARF.

O parser independente está em [`bridge_kick.h`](../include/sgx544/bridge_kick.h)
e [`bridge_kick.c`](../src/bridge_kick.c). O teste
[`test_bridge_kick.c`](../tests/host/test_bridge_kick.c) usa vetores sintéticos
para conferir offsets, contagens, handles opacos e truncamento. Isso testa o
parser em host; não testa chamadas reais do DDK nem consumo pelo hardware.

## Classes de comando do kernel

`_SGXMKIF_CMD_TYPE_` é um enum de 32 bits de Services. O extrator agora também
preserva enumeradores assinados, inclusive `FORCE_I32=-1`.

| Valor | Nome DWARF |
|---:|---|
| 0 | `SGXMKIF_CMD_TA` |
| 1 | `SGXMKIF_CMD_TRANSFER` |
| 2 | `SGXMKIF_CMD_2D` |
| 3 | `SGXMKIF_CMD_POWER` |
| 4 | `SGXMKIF_CMD_CONTEXTSUSPEND` |
| 5 | `SGXMKIF_CMD_CLEANUP` |
| 6 | `SGXMKIF_CMD_GETMISCINFO` |
| 7 | `SGXMKIF_CMD_PROCESS_QUEUES` |
| 8 | `SGXMKIF_CMD_DATABREAKPOINT` |
| 9 | `SGXMKIF_CMD_SETHWPERFSTATUS` |
| 10 | `SGXMKIF_CMD_FLUSHPDCACHE` |
| 11 | `SGXMKIF_CMD_MAX` |
| -1 | `SGXMKIF_CMD_FORCE_I32` |

Esses valores classificam solicitações de Services e indexam despacho no
driver; não são opcodes USSE2/PDS nem classes de pacote VDM. O extrator
recuperou a mesma lista nos módulos Amazon rev. 112 e Onda rev. 115.

## Evidência estática da submissão no rev. 115

No módulo Onda, `SGXScheduleCCBCommand` começa em `.text+0x257d0`.
`llvm-objdump -dr` mostra a função:

- compara a classe recebida com `10` (`.text+0x258b4`) e calcula o próximo
  índice como byte (`uxtb`), usando `índice << 5` para alcançar um registro
  de 32 bytes no ring;
- copia oito dwords para o slot, carrega o campo pendente em `device_data+0xa0`
  para a segunda palavra da origem e zera esse campo (`.text+0x258b0–0x258d0`);
- seleciona um ponteiro da tabela em `device_data+0x60+classe*4` e grava o
  valor no primeiro dword do slot (`.text+0x25950–0x25958`);
- incrementa o índice produtor de 8 bits, atualiza o espelho em
  `device_data+0x58`, define o bit 1 do controle host em `+0x24`, executa
  `dsb sy` e chama `OSWriteHWReg(base, 0x8ac8, 1)`, seguido por outra barreira
  (`.text+0x2595c–0x259a4`).

Isso confirma estaticamente o fluxo de montagem/submissão do driver Onda. O
nome “doorbell” para `0x8ac8` continua sendo inferência pelo local da escrita;
nenhuma leitura de registrador ou execução física foi observada. Os detalhes
de CCB do Onda concordam com o P5200 e Amazon, mas não revelam o consumidor do
ring, o significado dos seis dwords de payload, o protocolo do firmware ou a
gramática de comandos VDM.

## Comparação entre revisões e limites

O extrator hash-gated e o comparador
[`compare_sgx544_dwarf_layouts.py`](../tools/compare_sgx544_dwarf_layouts.py)
produziram layouts idênticos nos dois módulos para nove
estruturas: `_CTL_STATUS_`, `_MMU_CONTEXT_`, `_MMU_HEAP_`,
`_PVRSRV_SGX_KERNEL_CCB_`, `_PVRSRV_STUB_PBDESC_`,
`_SGXMKIF_CMDTA_SHARED_`, `_SGXMKIF_COMMAND_`, `_SGX_CCB_KICK_` e
`_SGX_INTERNEL_STATUS_UPDATE_`. O enum `_SGXMKIF_CMD_TYPE_` também é idêntico.
Esse cruzamento melhora a confiança na compatibilidade dos layouts observados
entre rev. 112 e 115. Ele não prova identidade do firmware, dos registradores,
do ISA ou dos comportamentos de runtime.

Ainda faltam o significado e os consumidores dos dados do CCB, a implementação
do parser de command/control streams de hardware, o formato real de Parameter
Memory, estados ISP/TSP e formatos de superfícies, efeitos de interrupções e
fences, além de qualquer validação física. Nada desta evidência constitui
aceleração 3D comprovada.

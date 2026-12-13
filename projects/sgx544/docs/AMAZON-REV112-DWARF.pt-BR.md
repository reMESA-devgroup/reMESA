# SGX544 rev. 112 no Kindle Fire: DWARF do módulo de kernel

Este achado acrescenta uma fonte SGX544 independente da Samsung/P5200. A
imagem contém um módulo de kernel ARM com nomes de símbolos e DWARF legível.
Ele ajuda a entender a camada de Serviços, a MMU, a submissão por CCB e a
gestão de Parameter Buffer. Não contém, por si só, a gramática dos comandos
VDM, a codificação completa da USSE2 nem dados de renderização.

## Identidade e proveniência

O pacote local é
OMAP4470-SGX544-112-Amazon-Jem-5163520.zip, com SHA-256
69d3cc6018382b724289aa0205af84ac040f82410060f1fd87f1aea5829b780b.
Ele contém uma seleção de membros extraídos e relatórios, não a OTA completa.
O README interno identifica a origem como a OTA Kindle Fire HD 8.9 de 2012
(jem), build 8.5.1/5163520, e informa que a verificação de assinatura da OTA
inteira não foi feita.

O membro
system/lib/modules/pvrsrvkm_sgx544_112.ko tem SHA-256
9206b92f11c687f4287f880983414b67f5a9b2de332042fed367f2c5d0cfb516,
Build ID f3418a933c57b61360a4511e0928ca3c0e48a805 e formato ELF32 ARM
little-endian, EABI5, relocável. A inspeção direta encontrou .debug_info,
.debug_line, .debug_str, .debug_loc e .symtab. llvm-dwarfdump --verify
validou as 43 unidades de compilação sem erros. O ELF mantém nomes de
arquivos e diretórios de build Amazon/Eurasia e do kernel jem.

A identificação do aparelho é compatível com as especificações oficiais:
Amazon lista o Fire HD 8.9 de 2012 com TI OMAP4470; a ficha da TI identifica
o SGX544 como núcleo gráfico do OMAP4470. O nome do módulo e o caminho de
build indicam a variante 544/112. Isso identifica o artefato analisado, mas
não demonstra que todos os campos ou comportamentos sejam iguais na
integração Samsung SGX544 rev. 115.

- [Especificações de aparelhos Fire HD da Amazon](https://developer.amazon.com/docs/device-specs/ft-device-specifications-firehd-models)
- [Ficha do OMAP4470 da Texas Instruments](https://www.ti.com/lit/po/swpt049/swpt049.pdf)
- OTA citada pelo README do pacote: https://fireos-tablet-src.s3.amazonaws.com/SPWlgIcokOMeToXmq2SpflNXkD/update-kindle-8.5.1_user_5163520.bin

O módulo não foi executado. O binário proprietário e os arquivos Ghidra não
foram copiados para este repositório ou para o pacote aberto.

## Conferência com o objeto OTA hospedado pela Amazon

Para confirmar a origem dos bytes, consultei dois intervalos HTTP 206 do
objeto S3 citado acima. A resposta do diretório central ZIP foi
631818387–633818386 de um objeto com 633818387 bytes e ETag
1fd3a88777b508c1055a488135e14cc3-41, igual ao registrado no pacote local.
O diretório central declara 1377 entradas. A busca nos nomes não encontrou
arquivos .dbg, .debug, .dwo, .dwp, .sym ou .pdb, nem diretório /.debug/.
O único nome que continha “debug” era system/bin/debuggerd. Portanto, o
companheiro libusc_SGX544_112.dbg referido pelo libusc não está na OTA
consultada.

O segundo intervalo, 465002387–466071437, cobre o cabeçalho ZIP e os bytes
comprimidos do módulo. Após descompressão, o membro tem 3107289 bytes,
CRC32 7cff5d2f e SHA-256
9206b92f11c687f4287f880983414b67f5a9b2de332042fed367f2c5d0cfb516,
idêntico ao membro do pacote local. Isso vincula os bytes analisados ao
objeto servido pela URL Amazon; a assinatura e o hash da imagem completa
continuam sem verificação.

## Estruturas recuperadas do DWARF

Os offsets abaixo vêm dos DIEs completos do módulo com o hash indicado acima.
O extrator tools/sgx544_dwarf_layouts.py chama llvm-dwarfdump, preserva o
hash do ELF e descarta declarações incompletas de tipos. Os nomes são
evidência de ABI e não garantem a mesma disposição em outra revisão.

### CCB do microkernel

| Tipo | Tamanho | Campos observados |
|---|---:|---|
| _SGXMKIF_COMMAND_ | 0x20 | ui32ServiceAddress em +0x00; ui32CacheControl em +0x04; ui32Data[6] em +0x08 |
| _PVRSRV_SGX_KERNEL_CCB_ | 0x2000 | asCommands[256] em +0x00; cada entrada mede 0x20 |
| _PVRSRV_SGX_CCB_CTL_ | 0x08 | ui32WriteOffset em +0x00; ui32ReadOffset em +0x04 |

Isso confirma, em um ELF de outra revisão e arquitetura de CPU, o registro
CCB de 32 bytes e o anel com 256 entradas já observados no material P5200 e
na interface pública SGX544. As unidades dos dois campos de controle e o
significado de ui32Data[6] continuam desconhecidos. Esse CCB é a interface de
serviço entre o driver e o microkernel; ele não é o formato de um pacote VDM.

### Dados compartilhados de TA/3D

_SGXMKIF_CMDTA_SHARED_ mede 0x468 bytes. O DWARF enumera:

| Offset | Campo |
|---:|---|
| +0x00 | ui32CtrlFlags |
| +0x04 | ui32NumTAStatusVals |
| +0x08 | ui32Num3DStatusVals |
| +0x0c–+0x28 | pares de contadores e endereços para sincronização das filas TA e 3D |
| +0x2c | sTA3DDependency, objeto de sincronização de 0x18 bytes |
| +0x44 | ui32NumSrcSyncs |
| +0x48 | asSrcSyncs[32] |
| +0x348 | sCtlTAStatusInfo[32] |
| +0x448 | sCtl3DStatusInfo[4] |

Os limites e o tamanho total concordam com as dimensões das matrizes e dos
tipos referenciados pelo DWARF. Isso ajuda a interpretar os dados de
sincronização que acompanham o kick. Não revela o conteúdo da Parameter
Memory nem os campos de estado do ISP/TSP.

### MMU, heap e intervalo virtual

| Tipo | Tamanho | Campos e offsets |
|---|---:|---|
| _MMU_CONTEXT_ | 0x1050 | diretório CPU em +0x04; endereço físico do diretório em +0x08; handle de memória em +0x0c; lista de PT em +0x10; psDevInfo em +0x1010; PID em +0x1014; nome em +0x1018; próximo em +0x104c |
| _MMU_HEAP_ | 0x50 | contexto +0x00; índice-base PD +0x04; contagem de PT +0x08; total de PTE utilizáveis +0x0c; controle de tamanho PDE +0x10; tamanho/largura/máscara de página de dados +0x14/+0x18/+0x1c; shift/largura/máscara/tamanho de PT +0x20..+0x2c; contagens PT alocadas/utilizáveis +0x30/+0x34; shift/largura/máscara de PD +0x38/+0x3c/+0x40; arenas virtual e de dispositivo +0x44/+0x48; indicador de mapeamento esparso +0x4c |
| DEV_ARENA_DESCRIPTOR_TAG | 0x1c | ID do heap +0x00; nome +0x04; base virtual do dispositivo +0x08; tamanho +0x0c; tipo +0x10; página de dados +0x14; ponteiro para informação pública do heap +0x18 |
| _PDUMP_MMU_ATTRIB_ | 0x30 | máscara de página +0x18; PTE válido +0x1c; tamanho PT +0x20; alinhamento PTE +0x24; máscara PDE +0x28; alinhamento PDE +0x2c |

Os nomes mostram explicitamente quais parâmetros o DDK guarda para
calcular índices e limites de páginas e diretórios. O DWARF descreve o layout
das estruturas; ele não fornece os valores preenchidos em execução nem
estabelece sozinho os bits de endereço, validade ou permissão das entradas.
Os campos do contexto ficam dentro da estrutura do driver e não são
registradores de hardware.

### Descritor de Parameter Buffer no lado do driver

PVRSRV_STUB_PBDESC mede 0x30 bytes:

| Offset | Campo |
|---:|---|
| +0x00/+0x04 | contagem de referências e tamanho total do PB |
| +0x08/+0x0c | informação de memória do descritor compartilhado e do descritor de hardware |
| +0x10/+0x14 | vetor e contagem de subalocações de memória |
| +0x18 | cookie de dispositivo |
| +0x1c/+0x20 | informações das áreas de bloco e bloco de hardware |
| +0x24 | endereço virtual de dispositivo do descritor de hardware |
| +0x28/+0x2c | vínculos da lista do driver |

O símbolo SGXAddSharedPBDescKM, em .text+0x30cbc, e os símbolos
SGXFindSharedPBDescKM e SGXUnrefSharedPBDescKM apontam para operações de
registro, busca e liberação desse objeto. PVRSRV_STUB_PBDESC é uma estrutura
de gerenciamento do driver: não a trate como a estrutura física de blocos do
PB consumida pela GPU.

## Âncoras de funções

O .symtab permite iniciar análise diretamente em rotinas de inicialização,
MMU e submissão, sem procurar endereços por strings:

| Função | Offset em .text |
|---|---:|
| SGXRegisterDevice | +0x29d88 |
| SGXInitialise | +0x2b644 |
| SGXScheduleCCBCommand | +0x2cd08 |
| SGXScheduleCCBCommandKM | +0x2cf9c |
| SGXDoKickKM | +0x2d6a4 |
| MMU_InvalidateDirectoryCache | +0x2e2e8 |
| MMU_UnmapPages | +0x2e5fc |
| MMU_MapPages | +0x2f5c4 |
| MMU_Alloc | +0x2f790 |
| MMU_Initialise | +0x2fdf4 |

Como o arquivo é relocável, esses valores são offsets de seção; não são
endereços virtuais de execução nem offsets de registradores da GPU.

Na importação Ghidra headless 12.1.4, o bloco .text começa em 0x10060.
Assim, o símbolo ELF .text+0x2fdf4 aparece em Ghidra 0x3fe54; a soma é
específica desse programa. O Ghidra importou as 43 unidades de compilação e 2400
tipos, mas a análise automática atingiu o limite de 180 segundos. O relatório
registrou também uma relocação externa de contig_page_data e avisos de
localizações de variáveis DWARF ARM não recuperadas. Por isso, esta nota usa
o mapeamento de endereços, os símbolos ELF, as linhas DWARF e o disassembly
com relocations; não trata os corpos de função parcialmente analisados como
decompilação completa.

## Reproduzir a extração

Extraia apenas o membro do pacote original e confira o hash antes de analisar:

    ARTIFACT=/path/to/OMAP4470-SGX544-112-Amazon-Jem-5163520.zip
    MODULE=/tmp/pvrsrvkm_sgx544_112.ko
    unzip -p "$ARTIFACT" system/lib/modules/pvrsrvkm_sgx544_112.ko > "$MODULE"
    sha256sum "$MODULE"
    llvm-dwarfdump --verify "$MODULE"
    python3 tools/sgx544_dwarf_layouts.py "$MODULE" --expected-sha256=9206b92f11c687f4287f880983414b67f5a9b2de332042fed367f2c5d0cfb516 --type=_SGXMKIF_COMMAND_ --type=_PVRSRV_SGX_KERNEL_CCB_ --type=_PVRSRV_SGX_CCB_CTL_ --type=_SGXMKIF_CMDTA_SHARED_ --type=_PVRSRV_STUB_PBDESC_ --type=_MMU_CONTEXT_ --type=_MMU_HEAP_

O teste de host exercita o parser do texto do llvm-dwarfdump, inclusive
layouts duplicados em várias unidades de compilação, grafias de tipos
diferentes, declarações incompletas e offsets que não podem ser resolvidos.
Ele não valida a GPU.

## Confiança e limites

| Afirmação | Confiança | Base |
|---|---|---|
| O membro ELF contém símbolos e seções DWARF legíveis | Alta | Hash do membro, readelf, llvm-dwarfdump e verificação das unidades |
| Os tamanhos e offsets das estruturas listadas correspondem a este ELF | Alta | DIEs completos do módulo com hash fixado; extração reproduzível |
| Os bytes do membro estão no objeto Amazon consultado | Alta | Intervalo S3 206 descomprimido, CRC32 e SHA-256 iguais ao membro local |
| A autenticidade da imagem OTA completa está verificada | Não | A imagem completa e sua assinatura não foram validadas nesta análise |
| Os layouts são idênticos aos do P5200 rev. 115 | Não estabelecida | Revisões e integrações diferentes; precisa de comparação própria |
| Os campos descrevem o formato físico de VDM, ISP/TSP, PB ou PTE | Não afirmada | Nomes e layouts de software não demonstram o consumo do hardware |
| Houve aceleração física ou triângulo renderizado | Não | Nenhum dispositivo foi executado ou medido |

As 11 bibliotecas userspace .so da seleção não têm .symtab nem seções
.debug_* e todas apontam para arquivos separados por .gnu_debuglink. Em
particular, a libusc incluída tem SHA-256
a85e0de44e5cb10b9a71fc9101c68347a63d97ee02eca0b9d69142ede1ac570b,
aponta para libusc_SGX544_112.dbg, CRC GNU 0x56b2a966. O índice completo da
OTA não contém esses sidecars. O kernel DWARF melhora a investigação de
submissão, alocação e MMU; a ISA USSE2, a ISA PDS, os streams VDM e o
funcionamento físico do pipeline continuam sendo alvos separados.

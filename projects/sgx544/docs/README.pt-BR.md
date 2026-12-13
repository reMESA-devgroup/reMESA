# Pesquisa de driver aberto para SGX544

**Estado: ferramentas iniciais de engenharia reversa. Isto ainda não é um driver gráfico.**

Este projeto estuda a PowerVR SGX544 encontrada em dispositivos como o Samsung
GT-P5200. Ele transforma observações específicas do driver distribuído em
ferramentas pequenas e revisáveis, documentando como cada observação foi
verificada. O objetivo é construir, com o tempo, um driver independente para
Linux e Mesa.

## O que já funciona

- Uma biblioteca C lê algumas estruturas relacionadas à SGX544 e preserva os
  valores cujo significado ainda não foi descoberto.
- Ferramentas experimentais reproduzem algumas operações observadas de
  preparação de dados USSE e PDS. Elas **não** decodificam todo o conjunto de
  instruções dos shaders.
- Um helper de estado de textura reproduz duas operações brutas do `libusc`:
  decomposição de offsets de constantes e inicialização de 18 palavras. O
  significado desses campos e o comportamento de amostragem no hardware são
  desconhecidos.
- É possível inspecionar e gerar um fragmento parcial de comando de desenho de
  seis palavras, desde que os campos brutos sejam fornecidos. O fragmento nunca
  foi enviado à GPU.
- Testes executados no computador verificam esses parsers e transformações com
  entradas de teste conhecidas.
- Scripts para Ghidra ajudam a coletar evidências de funções, chamadas e
  instruções.

O código serve para revisar e ampliar a engenharia reversa. No estado atual,
ele não renderiza um triângulo nem acelera gráficos.

## Compilar e executar as verificações locais

Dependências: CMake, um compilador C11 e Python 3 para os testes em Python.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j2
ctest --test-dir build --output-on-failure
```

Essas verificações são executadas pela CPU. Elas mostram que a lógica local
implementada se comporta como esperado nos casos testados; não mostram que a
GPU aceita os dados nem que algo foi renderizado.

## O que ainda falta

Os conjuntos completos de instruções USSE2 e PDS ainda não foram decodificados.
Também faltam o formato completo dos comandos de geometria, um par de shaders,
um render target inicializado, o caminho de gerenciamento de memória da GPU,
submissão via DRM, o driver Gallium e qualquer resultado de renderização em
hardware. NIR, EGL, GBM, DMA-BUF e Wayland ainda não foram integrados. Nenhum
renderizador por software é usado como substituto.

O [estado do primeiro triângulo](../INDEPENDENT-TRIANGLE.md) lista o que foi
reproduzido e o que ainda precisa ser descoberto.

## Por onde começar

- [Visão geral da arquitetura](SGX544-ARCHITECTURE.md): o que se sabe sobre o
  hardware e o caminho observado no driver do P5200.
- [Cobertura das evidências](COVERAGE.md): resumo do que foi implementado,
  parcialmente mapeado ou continua desconhecido.
- [Notas da versão r243](RELEASE-NOTES-R243.md): descobertas entre revisões,
  parsers e limites das verificações deste pacote.
- [Notas da versão r244](RELEASE-NOTES-R244.md): envelope USP e parser parcial
  do registro 1, sem presumir o significado dos demais registros.
- [Estado de USSE2 e PDS](USSE2-PDS-STATUS.md): campos de shader observados e
  limites das descobertas atuais.
- [Geração bruta de código fragment](USSE-FRAGMENT-CODEGEN.md): um emissor de
  palavras observado no setup GLES, ainda sem nomes de opcodes arquiteturais.
- [Nomes preservados no `libusc`](LIBUSC-RETAINED-NAMES.md): strings de assert
  que revelam nomes de helpers internos e mais alguns campos observados.
- [Constantes de estado de textura](TEXTURE-STATE-CONSTANTS.md): os dois
  helpers brutos, a proveniência dos binários e o que ainda falta descobrir.
- [Campos de operandos vetoriais USSE](USSE-VECTOR-OPERAND-FIELDS.md): um
  subconjunto de seletores brutos e duas posições de extensão, sem atribuir
  nomes de bancos de registradores.
- [Descritores de entrada UniFlex](UNIFLEX-INPUT-DESCRIPTORS.md): 142 entradas
  do compilador coincidem entre userspace Onda e P5200; não são opcodes de
  hardware da SGX544.
- [Formato USP do compilador](USP-FORMAT.pt-BR.md): envelope canônico,
  registros enquadrados e payloads 2–7 ainda sem semântica decodificada.
- [Notas do caminho PDS](PDS-AUX-EMITTER.md), [caminho de pixels](PDS-PIXEL-EMITTER.md),
  [atributos secundários](PDS-SECONDARY-ATTRIBUTES.md) e
  [palavras de estado do estágio](PDS-STAGE-STATE.md): evidências por trás das
  ferramentas parciais, incluindo uma transformação bruta do endereço de
  upload de atributos vertex. As palavras brutas não foram identificadas como
  opcodes arquiteturais.
- [Caminho de desenho](DRAW-PATH.md): percurso observado de uma chamada GLES
  até a submissão, incluindo o elo ainda desconhecido.
- [Notas de registradores](SGX544-REGISTER-MAP.md): escritas observadas no
  P5200 ficam separadas de candidatos públicos de outras integrações SGX544.
- [Candidatos de registradores PDS](PDS-REGISTER-CANDIDATES.md): campos de
  clock gate e invalidação de uma referência pública SGX544, com origem,
  limites e ferramenta de extração protegida por hash.
- [Mapa de heaps do P5200](P5200-HEAP-MAP.md): os 13 registros estáticos,
  incluindo TA, tiling, Parameter Memory, SyncInfo e heaps USE/PDS, com campos
  cruzados com o ABI público e comparação com a configuração pública DDK.
- [DWARF do Kindle Fire SGX544 rev. 112](AMAZON-REV112-DWARF.pt-BR.md):
  símbolos e layouts de CCB, TA, MMU, heaps e descritor de PB recuperados do
  módulo de kernel, com proveniência e limites por revisão.
- [DWARF do Onda V972 SGX544 rev. 115](ONDA-V972-REV115-DWARF.pt-BR.md):
  comparação do ABI de kick entre revisões e evidência estática da submissão;
  as bibliotecas userspace Onda não contêm DWARF, mas ainda servem para análise
  comparativa de binários stripped.
- [Caminho de crescimento/redução do PB](PB-GROW-SHRINK.md): helpers estáticos
  de Parameter Buffer e a condição que impede afirmar que o worker roda no
  caminho direto observado de `SGXKickTA`.
- [Transformação de contagem do draw](GL-DRAW-COUNT.md): aritmética por modo
  observada em `glDrawArrays` e cálculo candidato da palavra 0, ainda sem
  atribuir semântica VDM ao resultado.
- [Manifesto de evidências](EVIDENCE-MANIFEST.json): hashes das fontes,
  endereços, vínculos com o código e limites das afirmações registradas.

## Evidências e licença

O código-fonte deste repositório usa a licença MIT. Binários do fabricante e
bancos de projetos do Ghidra não estão incluídos. O manifesto de evidências
indica quais artefatos externos embasam cada descoberta. As notas técnicas
separam observações estáticas, interpretações e perguntas em aberto. Análise
estática e testes locais não substituem validação em hardware.

Consulte o arquivo [LICENSE](../LICENSE) para ver o texto completo da licença.

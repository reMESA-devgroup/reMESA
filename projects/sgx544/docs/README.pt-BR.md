# SGX544-reMESA

O alvo aqui é a PowerVR SGX544 do Samsung GT-P5200, com o DDK Android
1.12.2701748 como referência. A ideia é chegar a um driver independente no
Linux e no Mesa. Por enquanto, o que temos são ferramentas pra entender o que
o driver original fazia. Valeu ao Incogninto por compartilhar os binários que
permitiram a análise. Eles não vêm junto com o código.

## O que entrou no r235

Os binários foram stripados, mas sete chamadas a `__assert2` no `libusc`
ainda guardam seis nomes do assembler interno. A [tabela com os nomes e
endereços](LIBUSC-RETAINED-NAMES.md) mostra de onde saiu cada um. O arquivo de
debug não apareceu, e essas strings não viram uma tabela de símbolos.

Também entraram helpers de operandos USSE2, preparação do PDS e estado de
textura. Quando só sabemos onde o campo cai na palavra, deixamos o nome cru.
As seis palavras do VDM continuam sendo só um trecho do comando de desenho.
Elas ainda não foram enviadas à GPU. Nada de triângulo independente por
enquanto.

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
- [Manifesto de evidências](EVIDENCE-MANIFEST.json): hashes das fontes,
  endereços, vínculos com o código e limites das afirmações registradas.

## Evidências e licença

O código-fonte deste repositório usa a licença MIT. Binários do fabricante e
bancos de projetos do Ghidra não estão incluídos. O manifesto de evidências
indica quais artefatos externos embasam cada descoberta. As notas técnicas
separam observações estáticas, interpretações e perguntas em aberto. Análise
estática e testes locais não substituem validação em hardware.

Consulte o arquivo [LICENSE](../LICENSE) para ver o texto completo da licença.

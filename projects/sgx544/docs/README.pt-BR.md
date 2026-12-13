# Pesquisa de driver aberto para SGX544

**Estado: ferramentas iniciais de engenharia reversa. Isto ainda não é um driver gráfico.**

Este projeto estuda a PowerVR SGX544 encontrada em dispositivos como o Samsung
GT-P5200. Ele transforma observações específicas do driver distribuído em
ferramentas pequenas e revisáveis, documentando como cada observação foi
verificada. O objetivo é construir, com o tempo, um driver independente para
Linux e Mesa.

## O que saiu do forno

No GT-P5200, já dá pra seguir um caminho do driver até um fragmento de seis
dwords. Também deu pra separar a preparação de vetores de pixel, os atributos
secundários e um par de palavras de estado do PDS. A parte que ainda não fechei
é onde esse par entra na fila TA/CCB.

As notas desta rodada vieram do pacote de pesquisa. Os helpers mais novos
descritos nas notas ainda não estão neste checkout. Os testes do repositório
continuam sendo de host; nenhum deles manda esse fragmento pra GPU.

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
- [Notas do caminho PDS](PDS-AUX-EMITTER.md), [caminho de pixels](PDS-PIXEL-EMITTER.md),
  [atributos secundários](PDS-SECONDARY-ATTRIBUTES.md) e
  [palavras de estado do estágio](PDS-STAGE-STATE.md): evidências por trás das
  ferramentas parciais. As palavras brutas não foram identificadas como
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

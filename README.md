# PanelCut

Efeito FFGL gratuito para **Resolume Arena / Avenue 7+** (Windows e macOS) que recorta o vídeo em painéis geométricos animados, gerados em tempo real. Não precisa de máscaras pré-renderizadas.

![Reveal: os painéis abrem do centro para fora](docs/reveal.gif)

[**⬇ Descarregar a última versão (Windows e macOS)**](https://github.com/tiagoventura7/PanelCut/releases/latest)

## Formas

![Shapes: Arch, Rect, Ellipse, Diamond, Triangle e Circle](docs/shapes.png)

## Modos de imagem (Fit)

*Continuous*: os painéis são janelas para o mesmo vídeo. *Per Panel*: cada painel mostra o frame inteiro, sem deformar. *Slice*: cada painel mostra uma fatia vertical do vídeo, em sequência.

![Fit: Continuous, Per Panel e Slice](docs/fit.png)

## Circle e cantos arredondados

Com **Circle Box = Fill Panel** e **Count 1**, o PanelCut arredonda só os cantos do vídeo. Com Roundness 1, os painéis ficam em forma de cápsula.

![Circle: círculos, quadrados arredondados, cantos arredondados e cápsulas](docs/circle.png)

## Contorno e fundo

![Outline, fundo transparente e fundo escurecido](docs/look.png)

## Parâmetros

| Grupo | Parâmetro | O que faz |
|---|---|---|
| Panels | **Shape** | Arch, Rect, Ellipse, Diamond, Triangle, Circle |
| | **Count** | Número de painéis (1–64) |
| | **Height** | Altura máxima (fracção da altura do frame) |
| | **Height Variation** | 0 = todos iguais; 1 = alturas muito irregulares (ignorado com Count 1) |
| | **Seed** | Gera outro conjunto de alturas (e de ordem aleatória) |
| | **Width** | Largura total ocupada pelos painéis |
| | **Gap** | Espaço entre painéis |
| | **Align** | Bottom / Center / Top (no Top as formas ficam viradas para baixo) |
| | **Roundness (Rect)** | Cantos arredondados no Rect |
| | **Roundness (Circle)** | Só no Circle: raio dos cantos. 1 = círculo (ou cápsula em Fill Panel), valores menores = cantos arredondados, 0 = cantos retos |
| | **Circle Box** | Só no Circle. *Square*: forma quadrada com o lado mais curto do painel (círculos perfeitos). *Fill Panel*: ocupa o painel todo. Para arredondar só os cantos do vídeo: Count 1, Width 1, Height 1, Gap 0, Circle Box = Fill Panel, Roundness ~0.1 |
| | **Edge Softness** | Suaviza a borda |
| Image | **Fit** | *Continuous*: os painéis são janelas para o mesmo vídeo · *Per Panel*: cada painel mostra o frame inteiro (sem deformar) · *Slice*: cada painel mostra uma fatia vertical do vídeo |
| Reveal | **Reveal** | 0 → 1 abre os painéis um a um (bom para mapear num fader MIDI) |
| | **Reveal Order** | Left, Right, Center Out, Edges In, Random |
| | **Reveal Style** | Rise (sobe), Fade, Scale |
| | **Stagger** | 0 = todos ao mesmo tempo; 1 = um de cada vez |
| | **Wobble / Wobble Speed** | Alturas a oscilar continuamente |
| Look | **Outline / Outline Color** | Contorno (cor + opacidade) — fica bem como moldura de painel LED |
| | **Background** | Black, Transparent (mostra a layer de baixo), Dimmed |
| | **Dim Amount** | Intensidade do fundo no modo Dimmed |

Todas as medidas são relativas à altura do frame, por isso o layout é igual no preview e no output final.

## Instalar

Descarrega o zip da tua plataforma em **Releases** (ou em **Actions → último build → Artifacts**).

- **Windows:** copia `PanelCut.dll` para `Documentos\Resolume Arena\Extra Effects` (ou outra pasta configurada em *Preferences → Video → Plugins*).
- **macOS:** copia `PanelCut.bundle` para `~/Documents/Resolume Arena/Extra Effects`. Se o macOS bloquear o plugin por ter sido descarregado da internet:
  ```
  xattr -dr com.apple.quarantine ~/Documents/Resolume\ Arena/Extra\ Effects/PanelCut.bundle
  ```

Reinicia o Resolume. O efeito aparece como **PanelCut** na lista de efeitos.

## Compilar

Precisa de CMake ≥ 3.20. O FFGL SDK é descarregado automaticamente.

```bash
# Windows (Visual Studio 2022 ou mais recente)
cmake -S . -B build -A x64
cmake --build build --config Release        # → build/Release/PanelCut.dll

# macOS (Universal: Apple Silicon + Intel)
cmake -S . -B build -G Xcode -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
cmake --build build --config Release        # → build/Release/PanelCut.bundle
```

O GitHub Actions (`.github/workflows/build.yml`) compila as duas versões em cada push. Ao criar uma tag `v*` (ex.: `git tag v1.0.0 && git push --tags`), publica uma Release com os dois zips.

## Testar sem Resolume (Linux)

`tests/testhost.c` é um host FFGL mínimo (EGL headless) que carrega o plugin, aplica parâmetros e grava o resultado. Foi assim que se geraram as imagens deste README:

```bash
sudo apt install libglew-dev libegl-dev
cmake -S . -B build && cmake --build build
cd tests && gcc testhost.c -o testhost -lGLEW -lEGL -lGL -ldl
python3 make_input_docs.py && python3 make_docs.py   # precisa de numpy e pillow; grava em docs/
python3 render.py /tmp/teste.png                     # folha de testes com tests/input.png
```

## Licença

Código próprio sob licença MIT. Usa o [FFGL SDK](https://github.com/resolume/ffgl) da Resolume (licença própria, ver o repositório do SDK).

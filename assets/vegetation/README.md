# Vegetação low-poly

Foram extraídos dos packs importados e são utilizados apenas estes três
modelos LOD1 independentes, carregados por Assimp através da classe `Model`:

- `Pine_medium_1_LOD1`;
- `Pine_small_2_LOD1`;
- `Medium_oak_tree__001_LOD1`.

As texturas de cor base dos materiais de tronco e folhagem foram copiadas para
`optimized/`, incluindo o canal alfa das folhas. O mapa de folhagem do carvalho
foi reduzido de 4096×4096 para 2048×2048. Os restantes LODs, variantes,
estações, billboards e texturas permanecem apenas nos packs originais,
ignorados pelo Git, e não são usados pela aplicação.

## Recursos finais

- `pine_medium_lod1.obj/.mtl` + `pine_bark_baseColor.png` + `pine_clusters_baseColor.png`;
- `pine_small_lod1.obj/.mtl` + as mesmas texturas dos pinheiros;
- `oak_medium_lod1.obj/.mtl` + `oak_bark_baseColor.png` + `oak_cluster_baseColor.png`.

## Comparação de tamanho

| Conjunto | Tamanho aproximado |
|---|---:|
| Packs originais em `imported/` | 192 MB |
| Recursos finais em `optimized/` | 16 MB |
| Redução | aproximadamente 91,7% |

Os packs originais são mantidos localmente em `imported/` apenas como cópia de
segurança e estão excluídos pelo `.gitignore`. A aplicação não os carrega.

Foram consultados modelos de referência da biblioteca pública Poly Haven,
nomeadamente [Pine Tree 01](https://polyhaven.com/a/pine_tree_01) e [Tree Small
02](https://polyhaven.com/a/tree_small_02), ambos com licença CC0. Esses modelos
foram considerados demasiado pesados para a escala e o objetivo pedagógico da
aplicação, pelo que se optou por uma representação própria simples.

## Créditos e licença

Os três modelos selecionados são da autoria de **LOLIPOP** e foram obtidos a
partir dos packs Sketchfab:

- [Pine trees pack (lowpoly, game ready, LODs)](https://sketchfab.com/3d-models/pine-trees-pack-lowpoly-game-ready-lods-e1e9c07b8e2e445c943fec660beefba2);
- [Oak trees pack (17var, LODs, seasons, gameready)](https://sketchfab.com/3d-models/oak-trees-pack-17var-lods-seasons-gameready-a5e4e64f9f1d4089bdcc6170a9333393).

Licença: **CC BY 4.0**. Crédito obrigatório: “This work is based on the
Pine trees pack / Oak trees pack by LOLIPOP, licensed under CC BY 4.0.”

Foi tentado obter os GLB CC0 de baixa complexidade da biblioteca Codels
(Oak Tree, cerca de 1K triângulos, e Pine Tree), mas os endpoints de download
devolveram erro HTTP 502 no ambiente de desenvolvimento. Não foram guardados
ficheiros incompletos no repositório.

## Vegetação rasteira

Os quatro recursos finais são modelos OBJ independentes, carregados diretamente
pela aplicação através de Assimp:

- `grass_medium_1.obj` — 8 triângulos;
- `grass_medium_2.obj` — 10 triângulos;
- `grass_small_2.obj` — 6 triângulos;
- `hosta.obj` — 12 triângulos.

Todos têm normais e UVs. As bounding boxes foram recentradas horizontalmente e
a base foi alinhada com Y=0. As três variantes de erva reutilizam
`GrassAtlas_baseColor.png` (1024×1024, RGBA); o arbusto usa
`hosta1_baseColor.png` (512×512, RGBA). Os mapas normal e metallic/roughness
não são carregados, porque a aplicação usa iluminação Phong simples e não
possui um pipeline PBR.

O módulo `GroundCover` distribui as plantas com `Terrain::getHeight()` e
`Terrain::getSlope()`, mantém uma margem de exclusão de 0,66 unidades em torno
da pista para a erva e
usa agrupamentos pseudo-aleatórios. A erva é desenhada com
`glDrawElementsInstanced`; o arbusto usa a classe `Model` sobre o seu OBJ
independente. O nevoeiro existente é aplicado através dos mesmos
uniforms da vegetação arbórea.

### Créditos

- [Grass pack of 9 variants](https://sketchfab.com/3d-models/grass-pack-of-9-vars-lowpoly-game-ready-0561204a1fa14c17939300ee1108948b),
  de **LOLIPOP**, CC BY 4.0.
- [Bush + Ivy Pack LOWPOLY](https://sketchfab.com/3d-models/bush-ivy-pack-lowpoly-8013c47de07d4f96aa5d8b37f05eb4f6),
  de **EFX / sixonetwo**, CC BY 4.0.

Os ficheiros `license.txt` dos dois packs acompanham os recursos importados em
`imported/`. Os créditos e as licenças são preservados nesta documentação; os
packs originais permanecem ignorados pelo Git e não são necessários para
executar a aplicação.

### Exportação e validação

O carregamento final usa diretamente os quatro OBJ através de Assimp. A erva
mantém três VAOs e `glDrawElementsInstanced`; o arbusto usa `Model` sobre
`hosta.obj`. Assim, não há procura por nomes de malhas, transformações
selecionadas ou dependência da hierarquia dos glTF durante a execução.

Um teste temporário sem OpenGL confirmou individualmente a abertura dos quatro
OBJ, as normais, UVs, bounding boxes e a existência das texturas referenciadas
pelos MTL. Os recursos finais são autossuficientes em `groundcover/`.

Os recursos finais usados pela aplicação estão organizados em `groundcover/`:
quatro pares OBJ/MTL e as duas texturas referenciadas pelos MTL. A pasta ocupa
1.190.631 bytes (aproximadamente 1,14 MiB ou 1,19 MB em unidades decimais). Não contém
buffer glTF, glTF nem ficheiros de licença: os packs completos e as respetivas
licenças de origem continuam em `imported/`, ignorado pelo Git, e servem apenas
como arquivo de créditos/licenças.

Todos os recursos necessários à execução — os quatro OBJ, os quatro MTL e as
duas texturas — estão presentes e rastreados pelo Git. Os ficheiros importados
não são necessários para a execução.

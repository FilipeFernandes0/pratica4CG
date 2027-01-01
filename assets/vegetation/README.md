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

# Referências SHA-256 históricas

Estes hashes foram registrados na Sessão 02B para arquivos que existiam em diretórios temporários daquela sessão. Eles documentam a procedência histórica, mas não são usados por `sha256sum -c` nem são necessários para reproduzir M01. Os caminhos em `/tmp` expiraram ou podem não existir em outro computador.

| Artefato histórico | SHA-256 | Localizador original |
|---|---|---|
| PGM quadrantes `maxval=255` | `324a1a511e3376568ec4406d09b1f48a2c5b6592c6291c472af477822895d914` | `/tmp/v1-session02b.c8bV8E/baseline2/inputs/quadrants_mv255.pgm` |
| PGM quadrantes `maxval=180` | `9688ae8da6271f0c30dc9d9ab8c0c130f724534bd6286c5a102e5f806ed09de0` | `/tmp/v1-session02b.c8bV8E/baseline2/inputs/quadrants_mv180.pgm` |
| CSV baseline histórico | `5edc8ec438447d39c85da500778ac60850cefabe87fd34af0c2f7c6a00865f43` | `/tmp/v1-session02b.c8bV8E/baseline2/results.csv` |
| CSV M01 histórico | `e671b1f6e296a49b4f9f6cdc8bc52ec620061f72c6a4abaa5a4a583755746252` | `/tmp/v1-session02b.c8bV8E/m01-results/results.csv` |
| `src/formato_v1.c` original e composição | `15b8ec200d42497a80c9c1f2503fcceea705d81a916cf89740b4d4e7362facd0` | `/tmp/v1-session02b.c8bV8E/v1-original/src/formato_v1.c` e `composition/src/formato_v1.c` |
| `src/formato_v1.c` M01 | `3d8c40cc36c05faea6d943f5ec8e2066f71f5aa5265543d7763c99c6c6c6f134` | `/tmp/v1-session02b.c8bV8E/m01/src/formato_v1.c` |

Para validar os arquivos permanentes em qualquer checkout, use da raiz do repositório:

```sh
sha256sum -c experimentos/marcela_volante_b/referencias.sha256
```

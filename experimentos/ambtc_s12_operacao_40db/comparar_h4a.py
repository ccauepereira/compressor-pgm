#!/usr/bin/env python3
"""Une medição de referência versionada e piloto H4A com encoder/decoder."""
import csv, math, sys
from pathlib import Path

baseline_path, h4a_path, output_path = map(Path, sys.argv[1:])
base = {r["imagem"]: r for r in csv.DictReader(baseline_path.open())
        if r["variante"] == "v6_95a"}
h4a = {r["imagem"]: r for r in csv.DictReader(h4a_path.open())}
fields = ["imagem", "sse_base", "sse_h4a", "delta_sse", "psnr_base", "psnr_h4a",
          "delta_psnr", "bits_base", "bits_h4a", "bytes_base", "bytes_h4a",
          "tempo_base_s", "tempo_h4a_s", "rss_base_kib", "rss_h4a_kib",
          "sha_bin_igual", "sha_recon_igual"]
rows=[]
for name, h in h4a.items():
    b=base[name]
    rows.append({"imagem":name,"sse_base":b["sse"],"sse_h4a":h["sse_avaliador"],
      "delta_sse":int(h["sse_avaliador"])-int(b["sse"]),"psnr_base":b["psnr"],
      "psnr_h4a":h["psnr"],"delta_psnr":float(h["psnr"])-float(b["psnr"]),
      "bits_base":int(b["bytes"])*8,"bits_h4a":int(h["bytes"])*8,
      "bytes_base":b["bytes"],"bytes_h4a":h["bytes"],"tempo_base_s":b["encoder_s"],
      "tempo_h4a_s":h["encoder_s"],"rss_base_kib":b["encoder_rss_kib"],
      "rss_h4a_kib":h["encoder_rss_kib"],"sha_bin_igual":str(b["sha256_bin"]==h["sha256_bitstream"]).lower(),
      "sha_recon_igual":str(b["sha256_pgm"]==h["sha256_recon"]).lower()})
with output_path.open("w",newline="") as f:
    w=csv.DictWriter(f,fieldnames=fields);w.writeheader();w.writerows(rows)
finite=[r for r in rows if math.isfinite(float(r["psnr_base"]))]
print(f"n={len(rows)} finite={len(finite)} delta_sse={sum(int(r['delta_sse']) for r in rows)} "
      f"media_psnr_base={sum(float(r['psnr_base']) for r in finite)/len(finite):.9f} "
      f"media_psnr_h4a={sum(float(r['psnr_h4a']) for r in finite)/len(finite):.9f} "
      f"delta_media_psnr={sum(float(r['delta_psnr']) for r in finite)/len(finite):.9f} "
      f"tempo_base={sum(float(r['tempo_base_s']) for r in rows):.3f} "
      f"tempo_h4a={sum(float(r['tempo_h4a_s']) for r in rows):.3f}")

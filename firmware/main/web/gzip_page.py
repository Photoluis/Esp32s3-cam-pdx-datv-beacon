"""ESP32-S3-CAM_PDX DATV Beacon (IZ7PDX, GPL-3.0) - comprime la pagina web per il firmware (build): gzip massimo,
data fissa, così lo stesso index.html dà sempre lo stesso file. Uso: python gzip_page.py index.html index.html.gz"""
import gzip
import sys

data = open(sys.argv[1], "rb").read()
open(sys.argv[2], "wb").write(gzip.compress(data, compresslevel=9, mtime=0))

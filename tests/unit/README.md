# unit

`test_kvt_documented_vectors.py` comprueba checks KNX, campos y CRC de los tres vectores KVT documentados, y la corrupción descrita en la bitácora. No es una implementación del puente original ni prueba de parser de flujo, KNXnet/IP, UART o DALI real.

Ejecutar: `python -m unittest discover -s tests/unit -p "test_*.py" -v`.

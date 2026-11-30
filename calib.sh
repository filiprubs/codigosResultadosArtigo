for pf in 0.05 0.10 0.20; do python3 roda.py calib calib_$pf.csv ILSRVND 3 4 $pf; done
echo FIM > calib_fim.txt

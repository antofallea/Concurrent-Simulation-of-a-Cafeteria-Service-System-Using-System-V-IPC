Progetto: Mensa 'Oasi del Golfo' - versione estesa (implementazione di riferimento)
-----------------------------------------------------------------------------
Questa versione implementa:
- Ticketing via counter condiviso (Shared Memory)
- Posti a sedere gestiti con semaforo POSIX named (/sem_table_mensa)
- Mutex per aggiornare stato condiviso (/sem_mutex_mensa)
- Coda di messaggi ORD_KEY per ordini (operators)
- Coda di messaggi PAY_KEY per pagamenti (cashier)
- Manager esegue refill automatici e crea processi (operator, cashier, add_users)
- Operator riceve ordini e serve, può essere 'pausato' con SIGUSR1
- comm_disorder imposta terminate_flag per simulare interruzioni
- Log e CSV per giorno: sim_day_XX.csv
Compilare: make
Eseguire (demo): ./manager

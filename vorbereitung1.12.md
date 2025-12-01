# Aktueller Stand
## neues
* Seriel implementiert
* omp implementiert
* gui implmentiert

## waas fehlt noch
* festlegung auf
    * timing bibliothek (Moving average, lib. chrono)
        * Tanguy
    * programmstruktur
        * Dateien in ordner
    * test Parameter

* Test Commit für Seriell

* Granularität von omp
    * anzahl prozessoren?\
    da nur der rechenaufwändige teil paralleliseirt,\
    fast 100% cpu auslastung\
    oder weniger/stärker granular

* omp erweiterte funktionalität
    * 

* MPI implementieren
    * wie vorgehen?
    * was wollen wir damit?
    * konkrete nächste schritte

## zuteilung wer macht was?
* mail an Fehrenbach\
    develop als default\
    develop und main protected
* ein team MPI
    * Wie ändert sich omp granularität?
    * Wie viele Prozesse sind sinvoll?
* ein Team Test Commit
* ein Team begründugnen für entscheidungen festhalten
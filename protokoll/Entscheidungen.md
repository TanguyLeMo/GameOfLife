### generell
* new board vector damit dependencies verschwinden
* board als 2D-vector
    * durch "kreis anschauen" ist linear nicht effizienter

### OMP
* board initialisierung omp-parallel mit max num threads
* next_gen mit num threads

### MPI
* teile board auf in chunks num_chunks == num procs
* sende vollständignen chunk + border and worker
* worker sendet vollständigen neuen chunk an master
* master merged chunks
* num threads bei programmstart defininert

## CUDA
* jeder prozess sendet kompletten chunk an Grafikkarte
* berechnet und sendet zurück
* kernel "auflösung" keine entscheidung bisher einfach mal was gemacht

// Sample network of sixteen Pakistani cities used by the GUI demo.
// Distances come from the supplied demo; times and tolls are sample values
// chosen so that Chakwal -> Lahore (Distance mode) reproduces the demo result:
// Chakwal -> Jhelum -> Gujrat -> Lahore = 240 km, 3 h 45 min, PKR 300.
#pragma once
#include "Graph.h"

inline void loadPakistanSample(Graph& g) {
    int isb = g.addLocation("Islamabad",  0.773, 0.075);
    int rwp = g.addLocation("Rawalpindi", 0.598, 0.261);
    int jhl = g.addLocation("Jhelum",     0.773, 0.483);
    int ckw = g.addLocation("Chakwal",    0.460, 0.594);
    int guj = g.addLocation("Gujrat",     0.913, 0.642);
    int tlg = g.addLocation("Talagang",   0.244, 0.703);
    int lhr = g.addLocation("Lahore",     0.887, 0.892);
    int mwl = g.addLocation("Mianwali",   0.056, 0.908);
    // --- additional cities ---
    int pew = g.addLocation("Peshawar",   0.080, 0.200);
    int mdn = g.addLocation("Mardan",     0.230, 0.090);
    int atk = g.addLocation("Attock",     0.400, 0.225);
    int skt = g.addLocation("Sialkot",    0.970, 0.360);
    int sgd = g.addLocation("Sargodha",   0.520, 0.800);
    int fsd = g.addLocation("Faisalabad", 0.665, 0.775);
    int swl = g.addLocation("Sahiwal",    0.690, 0.985);
    int mtn = g.addLocation("Multan",     0.400, 0.985);

    //             from to   km  min  toll(PKR)
    g.addRoad(isb, rwp,  15,  25,    0);
    g.addRoad(rwp, ckw,  90,  85,    0);
    g.addRoad(rwp, jhl, 115, 100,  150);
    g.addRoad(ckw, jhl,  60,  60,    0);
    g.addRoad(jhl, guj,  60,  55,  100);
    g.addRoad(guj, lhr, 120, 110,  200);
    g.addRoad(jhl, lhr, 230, 200,  250);
    g.addRoad(isb, lhr, 380, 270, 1100);
    g.addRoad(rwp, lhr, 370, 300,  900);
    g.addRoad(ckw, tlg,  40,  45,    0);
    g.addRoad(tlg, mwl, 110, 120,    0);
    g.addRoad(ckw, mwl, 150, 170,    0);

    // --- roads of the additional cities (sample values) ---
    g.addRoad(pew, mdn,  60,  60,    0);
    g.addRoad(pew, atk, 100,  90,  300);
    g.addRoad(mdn, atk, 105,  95,    0);
    g.addRoad(atk, rwp,  80,  75,  200);
    g.addRoad(pew, isb, 170, 130,  600);
    g.addRoad(guj, skt,  85, 100,   50);
    g.addRoad(jhl, skt, 150, 150,  100);
    g.addRoad(ckw, sgd, 125, 120,    0);
    g.addRoad(tlg, sgd, 150, 150,    0);
    g.addRoad(mwl, sgd, 130, 140,    0);
    g.addRoad(sgd, fsd,  90,  80,    0);
    g.addRoad(fsd, lhr, 150, 110,  350);
    g.addRoad(fsd, swl, 130, 100,    0);
    g.addRoad(swl, lhr, 180, 130,  300);
    g.addRoad(swl, mtn, 170, 140,  400);
    g.addRoad(fsd, mtn, 240, 180,  600);
}

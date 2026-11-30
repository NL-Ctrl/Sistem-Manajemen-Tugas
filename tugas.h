#ifndef TUGAS_H
#define TUGAS_H

#include <string>

// 1. ENUM: Mengelompokkan status dan kategori secara terstruktur
enum TingkatKepentingan {
    TIDAK_PENTING = 0,
    PENTING = 1
};

enum StatusUrgensi {
    TIDAK_MENDESAK = 0,
    MENDESAK = 1
};

enum KuadranEisenhower {
    Q1_LAKUKAN = 1,      // Penting & Mendesak
    Q2_JADWALKAN = 2,    // Penting & Tidak Mendesak
    Q3_DELEGASIKAN = 3,  // Tidak Penting & Mendesak
    Q4_ELIMINASI = 4     // Tidak Penting & Tidak Mendesak
};

enum StatusTugas {
    BELUM_SELESAI = 0,
    SELESAI = 1
};

// 2. UNION: Menyimpan data hemat memori berdasarkan status tugas
union DetailStatus {
    int persentaseProgres;      // Dipakai jika BELUM_SELESAI (0 - 100%)
    char tanggalSelesai[12];    // Dipakai jika SELESAI (format: "YYYY-MM-DD")
};

// 3. STRUCT: Struktur data utama untuk satu item tugas
struct Tugas {
    int id;
    std::string namaTugas;
    std::string mataKuliah;
    std::string deadline;       // Format: "YYYY-MM-DD"
    int sisaHari;
    TingkatKepentingan kepentingan;
    StatusUrgensi urgensi;
    KuadranEisenhower kuadran;
    StatusTugas status;
    DetailStatus detail;        // Penggunaan Union di dalam Struct
};

// 4. DEKLARASI FUNGSI ALPRO (Menggunakan Pointer & Dynamic Array)
int hitungSisaHari(const std::string& deadlineStr);
StatusUrgensi tentukanUrgensi(int sisaHari);
KuadranEisenhower tentukanKuadran(TingkatKepentingan penting, StatusUrgensi urgensi);

// Manajemen Array Dinamis (Pointer)
void tambahTugas(Tugas*& daftar, int& jumlah, int& kapasitas, Tugas tugasBaru);
bool hapusTugas(Tugas* daftar, int& jumlah, int idTarget);
Tugas* cariTugasById(Tugas* daftar, int jumlah, int idTarget);

// Algoritma Sorting & Searching Manual
void urutkanTugas(Tugas* daftar, int jumlah);
int cariTugasKeyword(Tugas* daftar, int jumlah, const std::string& keyword, Tugas* hasilCari);

// Fitur Sekunder
Tugas* dapatkanSmartRecommendation(Tugas* daftar, int jumlah);
std::string deteksiKonflikTugas(Tugas* daftar, int jumlah);

// File I/O
void simpanKeFile(Tugas* daftar, int jumlah, const std::string& namaFile);
void muatDariFile(Tugas*& daftar, int& jumlah, int& kapasitas, const std::string& namaFile);

#endif // TUGAS_H
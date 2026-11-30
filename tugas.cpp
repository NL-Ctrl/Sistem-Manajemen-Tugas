#include "tugas.h"
#include <ctime>
#include <sstream>
#include <fstream>
#include <cstring>
#include <cmath>

// Fungsi pembantu internal untuk mengubah string ke huruf kecil (untuk search)
std::string keHurufKecil(std::string teks) {
    for (size_t i = 0; i < teks.length(); i++) {
        if (teks[i] >= 'A' && teks[i] <= 'Z') {
            teks[i] = teks[i] + 32;
        }
    }
    return teks;
}

// 1. Menghitung selisih hari dari hari ini ke deadline ("YYYY-MM-DD")
int hitungSisaHari(const std::string& deadlineStr) {
    int tahun = 0, bulan = 0, hari = 0;
    char pemisah;
    std::stringstream ss(deadlineStr);
    ss >> tahun >> pemisah >> bulan >> pemisah >> hari;

    std::tm tmDeadline = {};
    tmDeadline.tm_year = tahun - 1900;
    tmDeadline.tm_mon = bulan - 1;
    tmDeadline.tm_mday = hari;
    tmDeadline.tm_hour = 23;
    tmDeadline.tm_min = 59;

    std::time_t waktuDeadline = std::mktime(&tmDeadline);
    std::time_t waktuSekarang = std::time(nullptr);

    double selisihDetik = std::difftime(waktuDeadline, waktuSekarang);
    return static_cast<int>(selisihDetik / (60 * 60 * 24));
}

// 2. Struktur Kontrol: Menentukan status urgensi (<= 3 hari = Mendesak)
StatusUrgensi tentukanUrgensi(int sisaHari) {
    if (sisaHari <= 3) {
        return MENDESAK;
    } else {
        return TIDAK_MENDESAK;
    }
}

// 3. Struktur Kontrol: Mengelompokkan ke Kuadran Eisenhower
KuadranEisenhower tentukanKuadran(TingkatKepentingan penting, StatusUrgensi urgensi) {
    if (penting == PENTING && urgensi == MENDESAK) {
        return Q1_LAKUKAN;
    } else if (penting == PENTING && urgensi == TIDAK_MENDESAK) {
        return Q2_JADWALKAN;
    } else if (penting == TIDAK_PENTING && urgensi == MENDESAK) {
        return Q3_DELEGASIKAN;
    } else {
        return Q4_ELIMINASI;
    }
}

// 4. Pointer & Dynamic Array: Menambah tugas baru
void tambahTugas(Tugas*& daftar, int& jumlah, int& kapasitas, Tugas tugasBaru) {
    if (jumlah >= kapasitas) {
        int kapasitasBaru = (kapasitas == 0) ? 10 : kapasitas * 2;
        Tugas* arrayBaru = new Tugas[kapasitasBaru];

        for (int i = 0; i < jumlah; i++) {
            *(arrayBaru + i) = *(daftar + i);
        }

        delete[] daftar;
        daftar = arrayBaru;
        kapasitas = kapasitasBaru;
    }

    tugasBaru.sisaHari = hitungSisaHari(tugasBaru.deadline);
    tugasBaru.urgensi = tentukanUrgensi(tugasBaru.sisaHari);
    tugasBaru.kuadran = tentukanKuadran(tugasBaru.kepentingan, tugasBaru.urgensi);

    *(daftar + jumlah) = tugasBaru;
    jumlah++;
}

// 5. Pointer & Looping: Menghapus tugas berdasarkan ID
bool hapusTugas(Tugas* daftar, int& jumlah, int idTarget) {
    int indeksDitemukan = -1;
    for (int i = 0; i < jumlah; i++) {
        if ((daftar + i)->id == idTarget) {
            indeksDitemukan = i;
            break;
        }
    }

    if (indeksDitemukan == -1) return false;

    for (int i = indeksDitemukan; i < jumlah - 1; i++) {
        *(daftar + i) = *(daftar + i + 1);
    }
    jumlah--;
    return true;
}

// 6. Pointer: Mencari pointer ke satu tugas spesifik berdasarkan ID
Tugas* cariTugasById(Tugas* daftar, int jumlah, int idTarget) {
    for (int i = 0; i < jumlah; i++) {
        if ((daftar + i)->id == idTarget) {
            return (daftar + i);
        }
    }
    return nullptr;
}

// 7. Sorting Manual (Selection Sort): Urutkan Status -> Kuadran -> Deadline terdekat
void urutkanTugas(Tugas* daftar, int jumlah) {
    for (int i = 0; i < jumlah - 1; i++) {
        int minIdx = i;
        for (int j = i + 1; j < jumlah; j++) {
            Tugas* a = (daftar + j);
            Tugas* b = (daftar + minIdx);

            if (a->status != b->status) {
                if (a->status < b->status) minIdx = j;
            } else if (a->kuadran != b->kuadran) {
                if (a->kuadran < b->kuadran) minIdx = j;
            } else if (a->deadline < b->deadline) {
                minIdx = j;
            }
        }

        if (minIdx != i) {
            Tugas temp = *(daftar + i);
            *(daftar + i) = *(daftar + minIdx);
            *(daftar + minIdx) = temp;
        }
    }
}

// 8. Searching Manual (Linear Search): Cari berdasarkan kata kunci Nama Tugas atau Matkul
int cariTugasKeyword(Tugas* daftar, int jumlah, const std::string& keyword, Tugas* hasilCari) {
    int jumlahHasil = 0;
    std::string keyKecil = keHurufKecil(keyword);

    for (int i = 0; i < jumlah; i++) {
        std::string namaKecil = keHurufKecil((daftar + i)->namaTugas);
        std::string matkulKecil = keHurufKecil((daftar + i)->mataKuliah);

        if (namaKecil.find(keyKecil) != std::string::npos ||
            matkulKecil.find(keyKecil) != std::string::npos) {
            *(hasilCari + jumlahHasil) = *(daftar + i);
            jumlahHasil++;
        }
    }
    return jumlahHasil;
}

// 9. Fitur Sekunder: Smart Recommendation
Tugas* dapatkanSmartRecommendation(Tugas* daftar, int jumlah) {
    urutkanTugas(daftar, jumlah);
    for (int i = 0; i < jumlah; i++) {
        if ((daftar + i)->status == BELUM_SELESAI) {
            return (daftar + i);
        }
    }
    return nullptr;
}

// 10. Fitur Sekunder: Task Conflict Detection
std::string deteksiKonflikTugas(Tugas* daftar, int jumlah) {
    std::string laporanKonflik = "";
    int jumlahKonflik = 0;

    for (int i = 0; i < jumlah; i++) {
        if ((daftar + i)->status == SELESAI) continue;

        for (int j = i + 1; j < jumlah; j++) {
            if ((daftar + j)->status == SELESAI) continue;

            int selisih = std::abs((daftar + i)->sisaHari - (daftar + j)->sisaHari);
            if (selisih <= 1) {
                jumlahKonflik++;
                laporanKonflik += "• \"" + (daftar + i)->namaTugas + "\" & \"" +
                                  (daftar + j)->namaTugas + "\" (Deadline berdekatan/sama)\n";
            }
        }
    }

    if (jumlahKonflik == 0) {
        return "Aman! Tidak ada jadwal deadline tugas yang bentrok.";
    }
    return "Peringatan Konflik (" + std::to_string(jumlahKonflik) + "):\n" + laporanKonflik;
}

// 11. File I/O: Simpan data ke file teks
void simpanKeFile(Tugas* daftar, int jumlah, const std::string& namaFile) {
    std::ofstream file(namaFile);
    if (!file.is_open()) return;

    for (int i = 0; i < jumlah; i++) {
        Tugas* t = (daftar + i);
        file << t->id << "|"
             << t->namaTugas << "|"
             << t->mataKuliah << "|"
             << t->deadline << "|"
             << static_cast<int>(t->kepentingan) << "|"
             << static_cast<int>(t->status) << "|";

        if (t->status == BELUM_SELESAI) {
            file << t->detail.persentaseProgres << "\n";
        } else {
            file << t->detail.tanggalSelesai << "\n";
        }
    }
    file.close();
}

// 12. File I/O: Muat data dari file teks saat aplikasi dibuka
void muatDariFile(Tugas*& daftar, int& jumlah, int& kapasitas, const std::string& namaFile) {
    std::ifstream file(namaFile);
    if (!file.is_open()) return;

    jumlah = 0;
    std::string baris;
    while (std::getline(file, baris)) {
        if (baris.empty()) continue;

        std::stringstream ss(baris);
        std::string token;
        Tugas t;

        std::getline(ss, token, '|'); t.id = std::stoi(token);
        std::getline(ss, t.namaTugas, '|');
        std::getline(ss, t.mataKuliah, '|');
        std::getline(ss, t.deadline, '|');
        std::getline(ss, token, '|'); t.kepentingan = static_cast<TingkatKepentingan>(std::stoi(token));
        std::getline(ss, token, '|'); t.status = static_cast<StatusTugas>(std::stoi(token));
        std::getline(ss, token, '|');

        if (t.status == BELUM_SELESAI) {
            t.detail.persentaseProgres = std::stoi(token);
        } else {
            std::strncpy(t.detail.tanggalSelesai, token.c_str(), 11);
            t.detail.tanggalSelesai[11] = '\0';
        }

        tambahTugas(daftar, jumlah, kapasitas, t);
    }
    file.close();
}
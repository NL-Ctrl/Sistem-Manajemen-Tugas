#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QString>

#include "tugas.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class QCloseEvent;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    // Simpan data otomatis saat jendela ditutup
    void closeEvent(QCloseEvent *event) override;

private slots:
    void tambahTugasBaru();      // btnTambah
    void updateTugasTerpilih();  // btnUpdate
    void hapusTugasTerpilih();   // btnHapus
    void tandaiSelesai();        // btnSelesai
    void tabelDipilih();         // tabelTugas (itemSelectionChanged)
    void kataKunciBerubah();     // inputSearch (textChanged)

private:
    Ui::MainWindow *ui;

        void siapkanIkon(const QString &folder);

    // Data backend (array dinamis milik tugas.h / tugas.cpp)
    Tugas *daftar;
    int jumlah;
    int kapasitas;
    int nextId;
    QString pathFile;

    // Fungsi pembantu
    void siapkanTabel();
    void hubungkanSignalSlot();
    void refreshTampilan(int idDipilih = -1);
    void isiTabel(const Tugas *data, int n);
    void perbaruiPanelInfo();
    void bersihkanForm();
    bool bacaForm(QString &nama, QString &matkul);
    int idTerpilih() const;
    void simpanData();

        void siapkanPanelKiri();
};

#endif // MAINWINDOW_H

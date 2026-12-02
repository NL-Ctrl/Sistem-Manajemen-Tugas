#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QBrush>
#include <QCloseEvent>
#include <QColor>
#include <QCoreApplication>
#include <QDate>
#include <QDir>
#include <QHeaderView>
#include <QMessageBox>
#include <QStandardPaths>
#include <QTableWidgetItem>

#include <QCalendarWidget>
#include <QIcon>
#include <QPainter>
#include <QPen>
#include <QPixmap>
#include <QPolygonF>
#include <QApplication>
#include <QStyle>
#include <QStyleOptionViewItem>
#include <QStyledItemDelegate>
#include <QToolButton>
#include <QScrollArea>

#include <cstring>
#include <exception>
#include <string>

// ---------------------------------------------------------------------------
// Fungsi pembantu internal (static, hanya dipakai di file ini)
// ---------------------------------------------------------------------------

// Hitung ulang sisa hari, urgensi, dan kuadran memakai fungsi backend
static void hitungUlang(Tugas &t)
{
    t.sisaHari = hitungSisaHari(t.deadline);
    t.urgensi = tentukanUrgensi(t.sisaHari);
    t.kuadran = tentukanKuadran(t.kepentingan, t.urgensi);
}

// Warna sesuai legenda di UI: Q1 merah, Q2 kuning, Q3 oranye, Q4 hijau
static QColor warnaKuadran(KuadranEisenhower k)
{
    switch (k) {
    case Q1_LAKUKAN:     return QColor::fromRgb(0xef4444);
    case Q2_JADWALKAN:   return QColor::fromRgb(0xeab308);
    case Q3_DELEGASIKAN: return QColor::fromRgb(0xf97316);
    case Q4_ELIMINASI:   return QColor::fromRgb(0x22c55e);
    }
    return QColor::fromRgb(0x9ca3af);
}

static QString teksKuadran(KuadranEisenhower k)
{
    switch (k) {
    case Q1_LAKUKAN:     return "Q1 - Lakukan";
    case Q2_JADWALKAN:   return "Q2 - Jadwalkan";
    case Q3_DELEGASIKAN: return "Q3 - Delegasikan";
    case Q4_ELIMINASI:   return "Q4 - Eliminasi";
    }
    return "-";
}

// File teks memakai '|' sebagai pemisah dan '\n' sebagai akhir baris,
// jadi karakter itu tidak boleh ada di dalam input pengguna.
static QString bersihkanTeks(QString teks)
{
    teks.replace('|', '-');
    teks.replace('\n', ' ');
    teks.replace('\r', ' ');
    return teks.trimmed();
}

static QTableWidgetItem *buatItem(const QString &teks, Qt::Alignment rata = Qt::AlignLeft | Qt::AlignVCenter)
{
    QTableWidgetItem *item = new QTableWidgetItem(teks);
    item->setTextAlignment(rata);
    return item;
}

// Menggambar panah kecil. arah: 0 = bawah, 1 = kiri, 2 = kanan
static QPixmap buatPanah(int arah, const QColor &warna)
{
    const int ukuran = 16;          // ukuran logis
    const int px = ukuran * 2;      // render 2x agar tajam di layar HiDPI

    QPixmap pm(px, px);
    pm.fill(Qt::transparent);

    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(warna, 3.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);

    QPolygonF garis;
    const qreal s = px;
    switch (arah) {
    case 0:
        garis << QPointF(s * 0.25, s * 0.38) << QPointF(s * 0.50, s * 0.63) << QPointF(s * 0.75, s * 0.38);
        break;
    case 1:
        garis << QPointF(s * 0.62, s * 0.25) << QPointF(s * 0.37, s * 0.50) << QPointF(s * 0.62, s * 0.75);
        break;
    default:
        garis << QPointF(s * 0.38, s * 0.25) << QPointF(s * 0.63, s * 0.50) << QPointF(s * 0.38, s * 0.75);
        break;
    }
    p.drawPolyline(garis);
    p.end();

    pm.setDevicePixelRatio(2.0);
    return pm;
}

// Delegate untuk kolom Kuadran: stylesheet tabel (QTableWidget::item) membuat
// warna latar dari setBackground() diabaikan, jadi warnanya digambar manual
// sebagai "badge" berwarna.
class DelegateKuadran : public QStyledItemDelegate
{
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    void paint(QPainter *painter, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override
    {
        QStyleOptionViewItem opt = option;
        initStyleOption(&opt, index);

        // Gambar latar baris (seleksi, garis bawah, dll.) tanpa teks
        const QString teks = opt.text;
        opt.text.clear();
        opt.icon = QIcon();
        const QWidget *widget = opt.widget;
        QStyle *gaya = widget ? widget->style() : QApplication::style();
        gaya->drawPrimitive(QStyle::PE_PanelItemViewItem, &opt, painter, widget);

        // Gambar badge warna kuadran + teksnya
        const QBrush kuas = qvariant_cast<QBrush>(index.data(Qt::BackgroundRole));
        const QRect kotak = option.rect.adjusted(6, 5, -6, -6);

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setPen(Qt::NoPen);
        painter->setBrush(kuas.color());
        painter->drawRoundedRect(kotak, 6, 6);

        QFont huruf = option.font;
        huruf.setBold(true);
        painter->setFont(huruf);
        painter->setPen(QColor::fromRgb(0x0d0f14));
        painter->drawText(kotak, Qt::AlignCenter, teks);
        painter->restore();
    }
};

// ---------------------------------------------------------------------------
// Konstruktor & Destruktor
// ---------------------------------------------------------------------------

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , daftar(nullptr)
    , jumlah(0)
    , kapasitas(0)
    , nextId(1)
{
    ui->setupUi(this);

    // Tentukan lokasi file data
    QString folder = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (folder.isEmpty()) {
        folder = QCoreApplication::applicationDirPath();
    }
    QDir().mkpath(folder);
    pathFile = folder + "/data_tugas.txt";
    siapkanIkon(folder);

    // Label info ditampilkan sebagai teks biasa (nama tugas bisa berisi karakter < >)
    ui->labelRekomendasi->setTextFormat(Qt::PlainText);
    ui->labelKonflik->setTextFormat(Qt::PlainText);

    siapkanPanelKiri();
    siapkanTabel();
    hubungkanSignalSlot();

    // Muat data otomatis saat aplikasi dibuka
    try {
        muatDariFile(daftar, jumlah, kapasitas, pathFile.toLocal8Bit().toStdString());
    } catch (const std::exception &) {
        QMessageBox::warning(this, "Peringatan",
                             "Sebagian data pada file penyimpanan rusak dan tidak bisa dimuat.");
    }

    // ID baru = ID terbesar + 1
    for (int i = 0; i < jumlah; i++) {
        if ((daftar + i)->id >= nextId) {
            nextId = (daftar + i)->id + 1;
        }
    }

    refreshTampilan();
}

MainWindow::~MainWindow()
{
    simpanData();
    delete[] daftar;
    daftar = nullptr;
    delete ui;
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    simpanData();
    event->accept();
}

// ---------------------------------------------------------------------------
// Persiapan UI
// ---------------------------------------------------------------------------

void MainWindow::siapkanTabel()
{
    QHeaderView *header = ui->tabelTugas->horizontalHeader();
    header->setSectionResizeMode(0, QHeaderView::ResizeToContents); // ID
    header->setSectionResizeMode(1, QHeaderView::ResizeToContents); // Kuadran
    header->setSectionResizeMode(2, QHeaderView::Stretch);          // Nama Tugas
    header->setSectionResizeMode(3, QHeaderView::Stretch);          // Mata Kuliah
    header->setSectionResizeMode(4, QHeaderView::ResizeToContents); // Deadline
    header->setSectionResizeMode(5, QHeaderView::ResizeToContents); // Sisa Hari
    header->setSectionResizeMode(6, QHeaderView::ResizeToContents); // Status
    header->setSectionResizeMode(7, QHeaderView::ResizeToContents); // Detail / Progres

    // Kolom Kuadran digambar dengan delegate agar warnanya tampil
    ui->tabelTugas->setItemDelegateForColumn(1, new DelegateKuadran(ui->tabelTugas));

    // Deadline default: hari ini
    ui->inputDeadline->setDate(QDate::currentDate());
}

void MainWindow::siapkanPanelKiri()
{
    const QString gayaScroll =
        "QScrollArea { background: transparent; border: none; }";

    // --- A) Kotak konflik: tinggi dibatasi, isi panjang bisa di-scroll ---
    ui->labelKonflik->setWordWrap(true);
    ui->labelKonflik->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    ui->labelRekomendasi->setWordWrap(true);

    const int posisiKonflik = ui->layoutKiri->indexOf(ui->labelKonflik);
    ui->layoutKiri->removeWidget(ui->labelKonflik);

    QScrollArea *scrollKonflik = new QScrollArea(ui->panelKiri);
    scrollKonflik->setWidgetResizable(true);
    scrollKonflik->setFrameShape(QFrame::NoFrame);
    scrollKonflik->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scrollKonflik->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    scrollKonflik->setMinimumHeight(60);
    scrollKonflik->setMaximumHeight(150);
    scrollKonflik->setStyleSheet(gayaScroll);
    scrollKonflik->setWidget(ui->labelKonflik);
    scrollKonflik->viewport()->setAutoFillBackground(false);
    ui->layoutKiri->insertWidget(posisiKonflik, scrollKonflik);

    // --- B) Seluruh panel kiri: bisa di-scroll jika lebih tinggi dari jendela ---
    ui->layoutUtama->removeWidget(ui->panelKiri);

    QScrollArea *scrollKiri = new QScrollArea(ui->centralwidget);
    scrollKiri->setWidgetResizable(true);
    scrollKiri->setFrameShape(QFrame::NoFrame);
    scrollKiri->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scrollKiri->setFixedWidth(ui->panelKiri->maximumWidth() + 16);
    scrollKiri->setStyleSheet(gayaScroll);
    scrollKiri->setWidget(ui->panelKiri);
    scrollKiri->viewport()->setAutoFillBackground(false);
    ui->panelKiri->setAutoFillBackground(false);   // harus setelah setWidget()
    ui->layoutUtama->insertWidget(0, scrollKiri);

    // Jendela boleh lebih pendek karena panel kiri sudah bisa di-scroll
    setMinimumHeight(600);
}

void MainWindow::hubungkanSignalSlot()
{
    connect(ui->btnTambah,  &QPushButton::clicked, this, &MainWindow::tambahTugasBaru);
    connect(ui->btnUpdate,  &QPushButton::clicked, this, &MainWindow::updateTugasTerpilih);
    connect(ui->btnHapus,   &QPushButton::clicked, this, &MainWindow::hapusTugasTerpilih);
    connect(ui->btnSelesai, &QPushButton::clicked, this, &MainWindow::tandaiSelesai);

    connect(ui->inputSearch, &QLineEdit::textChanged, this, &MainWindow::kataKunciBerubah);
    connect(ui->tabelTugas,  &QTableWidget::itemSelectionChanged, this, &MainWindow::tabelDipilih);
}

// ---------------------------------------------------------------------------
// Slot: tombol & input
// ---------------------------------------------------------------------------

void MainWindow::tambahTugasBaru()
{
    QString nama, matkul;
    if (!bacaForm(nama, matkul)) return;

    Tugas baru;
    baru.id = nextId++;
    baru.namaTugas = nama.toStdString();
    baru.mataKuliah = matkul.toStdString();
    baru.deadline = ui->inputDeadline->date().toString("yyyy-MM-dd").toStdString();
    baru.kepentingan = static_cast<TingkatKepentingan>(ui->comboKepentingan->currentIndex());
    baru.status = BELUM_SELESAI;
    baru.detail.persentaseProgres = ui->spinProgres->value();

    // sisaHari, urgensi, dan kuadran dihitung di dalam tambahTugas()
    tambahTugas(daftar, jumlah, kapasitas, baru);

    const int idBaru = baru.id;
    bersihkanForm();
    refreshTampilan(idBaru);
    simpanData();
}

void MainWindow::updateTugasTerpilih()
{
    const int id = idTerpilih();
    if (id < 0) {
        QMessageBox::information(this, "Info", "Pilih dulu tugas yang ingin diupdate dari tabel.");
        return;
    }

    QString nama, matkul;
    if (!bacaForm(nama, matkul)) return;

    Tugas *t = cariTugasById(daftar, jumlah, id);
    if (t == nullptr) return;

    t->namaTugas = nama.toStdString();
    t->mataKuliah = matkul.toStdString();
    t->deadline = ui->inputDeadline->date().toString("yyyy-MM-dd").toStdString();
    t->kepentingan = static_cast<TingkatKepentingan>(ui->comboKepentingan->currentIndex());

    // Progres hanya berlaku untuk tugas yang belum selesai (union)
    if (t->status == BELUM_SELESAI) {
        t->detail.persentaseProgres = ui->spinProgres->value();
    }

    hitungUlang(*t);
    refreshTampilan(id);
    simpanData();
}

void MainWindow::hapusTugasTerpilih()
{
    const int id = idTerpilih();
    if (id < 0) {
        QMessageBox::information(this, "Info", "Pilih dulu tugas yang ingin dihapus dari tabel.");
        return;
    }

    const QMessageBox::StandardButton jawab = QMessageBox::question(
        this, "Konfirmasi", "Yakin ingin menghapus tugas ini?",
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (jawab != QMessageBox::Yes) return;

    if (hapusTugas(daftar, jumlah, id)) {
        bersihkanForm();
        refreshTampilan();
        simpanData();
    }
}

void MainWindow::tandaiSelesai()
{
    const int id = idTerpilih();
    if (id < 0) {
        QMessageBox::information(this, "Info", "Pilih dulu tugas yang ingin ditandai selesai.");
        return;
    }

    Tugas *t = cariTugasById(daftar, jumlah, id);
    if (t == nullptr) return;

    if (t->status == SELESAI) {
        QMessageBox::information(this, "Info", "Tugas ini sudah ditandai selesai.");
        return;
    }

    // Union: ganti isi dari persentaseProgres menjadi tanggalSelesai
    t->status = SELESAI;
    const std::string hariIni = QDate::currentDate().toString("yyyy-MM-dd").toStdString();
    std::strncpy(t->detail.tanggalSelesai, hariIni.c_str(), 11);
    t->detail.tanggalSelesai[11] = '\0';

    refreshTampilan(id);
    simpanData();
}

void MainWindow::tabelDipilih()
{
    const int id = idTerpilih();
    if (id < 0) return;

    const Tugas *t = cariTugasById(daftar, jumlah, id);
    if (t == nullptr) return;

    // Tampilkan data tugas terpilih di form agar mudah diedit
    ui->inputNamaTugas->setText(QString::fromStdString(t->namaTugas));
    ui->inputMatkul->setText(QString::fromStdString(t->mataKuliah));
    ui->inputDeadline->setDate(QDate::fromString(QString::fromStdString(t->deadline), "yyyy-MM-dd"));
    ui->comboKepentingan->setCurrentIndex(static_cast<int>(t->kepentingan));
    ui->spinProgres->setValue(t->status == BELUM_SELESAI ? t->detail.persentaseProgres : 100);
}

void MainWindow::kataKunciBerubah()
{
    refreshTampilan(idTerpilih());
}

// ---------------------------------------------------------------------------
// Tampilan
// ---------------------------------------------------------------------------

void MainWindow::refreshTampilan(int idDipilih)
{
    // Sisa hari bisa berubah seiring waktu, jadi hitung ulang semua
    for (int i = 0; i < jumlah; i++) {
        hitungUlang(*(daftar + i));
    }

    // Urutan: Status -> Kuadran -> Deadline
    urutkanTugas(daftar, jumlah);

    // Filter pencarian (linear search di backend)
    const QString kunci = ui->inputSearch->text().trimmed();
    if (kunci.isEmpty() || jumlah == 0) {
        isiTabel(daftar, jumlah);
    } else {
        Tugas *hasil = new Tugas[jumlah];
        const int n = cariTugasKeyword(daftar, jumlah, kunci.toStdString(), hasil);
        isiTabel(hasil, n);
        delete[] hasil;
    }

    // Pilih kembali baris yang tadi dipilih
    if (idDipilih >= 0) {
        ui->tabelTugas->blockSignals(true);
        for (int r = 0; r < ui->tabelTugas->rowCount(); r++) {
            if (ui->tabelTugas->item(r, 0)->text().toInt() == idDipilih) {
                ui->tabelTugas->selectRow(r);
                break;
            }
        }
        ui->tabelTugas->blockSignals(false);
    }

    perbaruiPanelInfo();
}

void MainWindow::isiTabel(const Tugas *data, int n)
{
    if (data == nullptr || n < 0) {
        n = 0;
    }

    ui->tabelTugas->blockSignals(true);
    ui->tabelTugas->clearContents();
    ui->tabelTugas->setRowCount(n);

    const Qt::Alignment tengah = Qt::AlignCenter;

    for (int r = 0; r < n; r++) {
        const Tugas &t = data[r];
        const bool selesai = (t.status == SELESAI);

        // Kolom 5: Sisa Hari
        QString teksSisa;
        if (selesai) {
            teksSisa = "-";
        } else if (t.sisaHari < 0) {
            teksSisa = QString("Lewat %1 hari").arg(-t.sisaHari);
        } else {
            teksSisa = QString("%1 hari").arg(t.sisaHari);
        }

        // Kolom 7: Detail / Progres (union)
        QString teksDetail;
        if (selesai) {
            teksDetail = "Selesai: " + QString::fromUtf8(t.detail.tanggalSelesai);
        } else {
            teksDetail = QString("%1%").arg(t.detail.persentaseProgres);
        }

        QTableWidgetItem *itemKuadran = buatItem(teksKuadran(t.kuadran), tengah);
        itemKuadran->setBackground(QBrush(warnaKuadran(t.kuadran)));
        itemKuadran->setForeground(QBrush(QColor::fromRgb(0x0d0f14)));
        QFont f = itemKuadran->font();
        f.setBold(true);
        itemKuadran->setFont(f);

        ui->tabelTugas->setItem(r, 0, buatItem(QString::number(t.id), tengah));
        ui->tabelTugas->setItem(r, 1, itemKuadran);
        ui->tabelTugas->setItem(r, 2, buatItem(QString::fromStdString(t.namaTugas)));
        ui->tabelTugas->setItem(r, 3, buatItem(QString::fromStdString(t.mataKuliah)));
        ui->tabelTugas->setItem(r, 4, buatItem(QString::fromStdString(t.deadline), tengah));
        ui->tabelTugas->setItem(r, 5, buatItem(teksSisa, tengah));
        ui->tabelTugas->setItem(r, 6, buatItem(selesai ? "Selesai" : "Belum Selesai", tengah));
        ui->tabelTugas->setItem(r, 7, buatItem(teksDetail, tengah));

        // Tugas selesai ditampilkan redup
        if (selesai) {
            for (int c = 0; c < 8; c++) {
                if (c == 1) continue; // kolom kuadran tetap berwarna
                ui->tabelTugas->item(r, c)->setForeground(QBrush(QColor::fromRgb(0x6b7280)));
            }
        }
    }
    ui->tabelTugas->blockSignals(false);
}

void MainWindow::perbaruiPanelInfo()
{
    // Smart Recommendation
    if (jumlah == 0) {
        ui->labelRekomendasi->setText("Belum ada tugas. Tambahkan tugas terlebih dahulu.");
    } else {
        const Tugas *rek = dapatkanSmartRecommendation(daftar, jumlah);
        if (rek == nullptr) {
            ui->labelRekomendasi->setText("Semua tugas sudah selesai. Kerja bagus!");
        } else {
            QString sisa = (rek->sisaHari < 0)
                ? QString("terlambat %1 hari").arg(-rek->sisaHari)
                : QString("%1 hari lagi").arg(rek->sisaHari);
            ui->labelRekomendasi->setText(
                QString("Kerjakan dulu: %1 (%2)\n%3 | Deadline %4 (%5)")
                    .arg(QString::fromStdString(rek->namaTugas),
                         QString::fromStdString(rek->mataKuliah),
                         teksKuadran(rek->kuadran),
                         QString::fromStdString(rek->deadline),
                         sisa));
        }
    }

    // Deteksi konflik deadline
    ui->labelKonflik->setText(QString::fromStdString(deteksiKonflikTugas(daftar, jumlah)));
}

// ---------------------------------------------------------------------------
// Pembantu lain
// ---------------------------------------------------------------------------

bool MainWindow::bacaForm(QString &nama, QString &matkul)
{
    nama = bersihkanTeks(ui->inputNamaTugas->text());
    matkul = bersihkanTeks(ui->inputMatkul->text());

    if (nama.isEmpty()) {
        QMessageBox::warning(this, "Input tidak lengkap", "Nama tugas tidak boleh kosong.");
        ui->inputNamaTugas->setFocus();
        return false;
    }
    if (matkul.isEmpty()) {
        QMessageBox::warning(this, "Input tidak lengkap", "Mata kuliah tidak boleh kosong.");
        ui->inputMatkul->setFocus();
        return false;
    }
    return true;
}

void MainWindow::bersihkanForm()
{
    ui->tabelTugas->blockSignals(true);
    ui->tabelTugas->clearSelection();
    ui->tabelTugas->blockSignals(false);

    ui->inputNamaTugas->clear();
    ui->inputMatkul->clear();
    ui->inputDeadline->setDate(QDate::currentDate());
    ui->comboKepentingan->setCurrentIndex(0);
    ui->spinProgres->setValue(0);
}

int MainWindow::idTerpilih() const
{
    const QModelIndexList baris = ui->tabelTugas->selectionModel()->selectedRows();
    if (baris.isEmpty()) return -1;

    const QTableWidgetItem *item = ui->tabelTugas->item(baris.first().row(), 0);
    return item ? item->text().toInt() : -1;
}

void MainWindow::simpanData()
{
    simpanKeFile(daftar, jumlah, pathFile.toLocal8Bit().toStdString());
}

void MainWindow::siapkanIkon(const QString &folder)
{
    const QColor terang = QColor::fromRgb(0xe5e7eb);

    // 1) Panah dropdown untuk QDateEdit dan QComboBox (lewat stylesheet)
    const QString fileBawah = folder + "/panah_bawah.png";
    buatPanah(0, terang).save(fileBawah, "PNG");

    setStyleSheet(styleSheet() + QString(
        "QDateEdit::drop-down, QComboBox::drop-down {"
        "  subcontrol-origin: padding; subcontrol-position: center right;"
        "  border: none; width: 28px; }"
        "QDateEdit::down-arrow, QComboBox::down-arrow {"
        "  image: url(\"%1\"); width: 16px; height: 16px; }"
    ).arg(fileBawah));

    // 2) Panah maju/mundur bulan di popup kalender
    QCalendarWidget *kalender = ui->inputDeadline->calendarWidget();
    if (kalender != nullptr) {
        if (QToolButton *prev = kalender->findChild<QToolButton *>("qt_calendar_prevmonth")) {
            prev->setIcon(QIcon(buatPanah(1, terang)));
            prev->setIconSize(QSize(18, 18));
        }
        if (QToolButton *next = kalender->findChild<QToolButton *>("qt_calendar_nextmonth")) {
            next->setIcon(QIcon(buatPanah(2, terang)));
            next->setIconSize(QSize(18, 18));
        }
    }
}
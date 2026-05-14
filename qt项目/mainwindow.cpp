#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include "gamewidget.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    setWindowTitle("Dungeon Game");
    setCentralWidget(new GameWidget(this));
    resize(800, 600);
}

MainWindow::~MainWindow()
{
    delete ui;
}

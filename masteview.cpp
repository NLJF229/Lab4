#include "masteview.h"
#include "ui_masteview.h"

MasteView::MasteView(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::MasteView)
{
    ui->setupUi(this);
}

MasteView::~MasteView()
{
    delete ui;
}

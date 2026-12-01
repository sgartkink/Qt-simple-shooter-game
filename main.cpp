#include "ui/mainwindow.h"
#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    MainWindow w;
    w.show();

    return a.exec();
}

//TODO:
/*
 * 4. granaty - DONE
 * 5. wiecej broni i amunicji - DONE
 * 6. wchodzenie do budynkow - DONE
 * 7. skrzynie - DONE
 * 8. snajperka - DONE
 * 9. AI dla botow - DONE
 * 10. prostsze generowanie mapy - DONE
 * 11. menu gracza, paski życia, amunicji itp - DONE
 * 12. poprawa granatów: animacja wybuchu, zmiana obrażeń, zasięgu, inaczej liczony tor ruchu, możliwość ustalania prędkości - DONE
 * 13. pole widzenia gracza - DONE
 * 14. shotgun wystrzeliwuje kilka naboi na raz - DONE
 * 15. playerbarwidget jest zawsze w rogu - DONE
 * 16. bouncing grenade off the itemsonscene - DONE
 * 17. the bot uses the sniper rifle: switches to it and looks through the scope when the player is far away,
 *     and scans with it while searching the last seen spot - DONE
 */

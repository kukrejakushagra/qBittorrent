find_package(Qt6 ${minQt6Version} REQUIRED COMPONENTS Widgets Svg)

# CMAKE_AUTO_UI causes unnecessary rebuilds
qt_wrap_ui(UI_HEADERS
    aboutdialog.ui
    addnewtorrentdialog.ui
    addtorrentparamswidget.ui
    autoexpandabledialog.ui
    banlistoptionsdialog.ui
    cookiesdialog.ui
    deletionconfirmationdialog.ui
    downloadfromurldialog.ui
    executionlogwidget.ui
    ipsubnetwhitelistoptionsdialog.ui
    mainwindow.ui
    optionsdialog.ui
    previewselectdialog.ui
    properties/peersadditiondialog.ui
    properties/propertieswidget.ui
    rss/automatedrssdownloader.ui
    rss/rssfeeddialog.ui
    rss/rsswidget.ui
    search/searchjobwidget.ui
    search/searchpluginselectdialog.ui
    search/searchpluginsourcedialog.ui
    search/searchwidget.ui
    shutdownconfirmdialog.ui
    speedlimitdialog.ui
    statsdialog.ui
    torrentcategorydialog.ui
    torrentcontentlayoutdialog.ui
    torrentcreatordialog.ui
    torrentoptionsdialog.ui
    torrentsharelimitswidget.ui
    torrenttagsdialog.ui
    trackerentriesdialog.ui
    trackersadditiondialog.ui
    uithemedialog.ui
    watchedfolderoptionsdialog.ui
)

add_library(qbt_gui STATIC
    # headers
    aboutdialog.h
    addnewtorrentdialog.h
    addtorrentparamswidget.h
    advancedsettings.h
    autoexpandabledialog.h
    banlistoptionsdialog.h
    color.h
    colorscheme.h
    cookiesdialog.h
    cookiesmodel.h
    deletionconfirmationdialog.h
    desktopintegration.h
    downloadfromurldialog.h
    executionlogwidget.h
    filterpatternformat.h
    filterpatternformatmenu.h
    flowlayout.h
    fspathedit.h
    fspathedit_p.h
    guiaddtorrentmanager.h
    guiapplicationcomponent.h
    hidabletabwidget.h
    interfaces/iguiapplication.h
    ipsubnetwhitelistoptionsdialog.h
    lineedit.h
    log/logfiltermodel.h
    log/loglistview.h
    log/logmodel.h
    mainwindow.h
    minimal/detailspane.h
    minimal/minimaladdtrackersdialog.h
    minimal/minimalremovedialog.h
    minimal/minimalsharedialog.h
    minimal/minimalsettingsdialog.h
    minimal/minimaltray.h
    minimal/minimalwindow.h
    minimal/miniwindow.h
    minimal/torrentadder.h
    optionsdialog.h
    powermanagement/inhibitor.h
    powermanagement/powermanagement.h
    previewlistdelegate.h
    previewselectdialog.h
    progressbarpainter.h
    properties/downloadedpiecesbar.h
    properties/peerlistsortmodel.h
    properties/peerlistwidget.h
    properties/peersadditiondialog.h
    properties/pieceavailabilitybar.h
    properties/piecesbar.h
    properties/propertieswidget.h
    properties/proptabbar.h
    properties/speedplotview.h
    properties/speedwidget.h
    raisedmessagebox.h
    rss/articlelistwidget.h
    rss/automatedrssdownloader.h
    rss/feedlistwidget.h
    rss/htmlbrowser.h
    rss/rssfeeddialog.h
    rss/rsswidget.h
    search/searchjobwidget.h
    search/searchpluginselectdialog.h
    search/searchpluginsourcedialog.h
    search/searchsortmodel.h
    search/searchwidget.h
    shutdownconfirmdialog.h
    speedlimitdialog.h
    statsdialog.h
    statusbar.h
    torrentcategorydialog.h
    torrentcontentfiltermodel.h
    torrentcontentitemdelegate.h
    torrentcontentlayoutdialog.h
    torrentcontentlayoutmodel.h
    torrentcontentmodel.h
    torrentcontentmodelfile.h
    torrentcontentmodelfolder.h
    torrentcontentmodelitem.h
    torrentcontentwidget.h
    torrentcreatordialog.h
    torrentoptionsdialog.h
    torrentsharelimitswidget.h
    torrenttagsdialog.h
    trackerentriesdialog.h
    trackerlist/trackerlistitemdelegate.h
    trackerlist/trackerlistmodel.h
    trackerlist/trackerlistsortmodel.h
    trackerlist/trackerlistwidget.h
    trackersadditiondialog.h
    transferlistdelegate.h
    transferlistfilters/basefilterwidget.h
    transferlistfilters/categoryfiltermodel.h
    transferlistfilters/categoryfilterproxymodel.h
    transferlistfilters/categoryfilterwidget.h
    transferlistfilters/statusfilterwidget.h
    transferlistfilters/tagfiltermodel.h
    transferlistfilters/tagfilterproxymodel.h
    transferlistfilters/tagfilterwidget.h
    transferlistfilters/trackersfilterwidget.h
    transferlistfilters/trackerstatusfilterwidget.h
    transferlistfilterswidget.h
    transferlistfilterswidgetitem.h
    transferlistmodel.h
    transferlistsortmodel.h
    transferlistwidget.h
    trayiconstyle.h
    tristateaction.h
    tristatewidget.h
    uithemecommon.h
    uithemedialog.h
    uithememanager.h
    uithemesource.h
    utils.h
    utils/keysequence.h
    watchedfolderoptionsdialog.h
    watchedfoldersmodel.h
    windowstate.h

    # sources
    aboutdialog.cpp
    addnewtorrentdialog.cpp
    addtorrentparamswidget.cpp
    advancedsettings.cpp
    autoexpandabledialog.cpp
    banlistoptionsdialog.cpp
    cookiesdialog.cpp
    cookiesmodel.cpp
    deletionconfirmationdialog.cpp
    desktopintegration.cpp
    downloadfromurldialog.cpp
    executionlogwidget.cpp
    filterpatternformatmenu.cpp
    flowlayout.cpp
    fspathedit.cpp
    fspathedit_p.cpp
    guiaddtorrentmanager.cpp
    hidabletabwidget.cpp
    ipsubnetwhitelistoptionsdialog.cpp
    lineedit.cpp
    log/logfiltermodel.cpp
    log/loglistview.cpp
    log/logmodel.cpp
    mainwindow.cpp
    minimal/detailspane.cpp
    minimal/minimaladdtrackersdialog.cpp
    minimal/minimalremovedialog.cpp
    minimal/minimalsharedialog.cpp
    minimal/minimalsettingsdialog.cpp
    minimal/minimaltray.cpp
    minimal/minimalwindow.cpp
    minimal/miniwindow.cpp
    minimal/torrentadder.cpp
    optionsdialog.cpp
    powermanagement/inhibitor.cpp
    powermanagement/powermanagement.cpp
    previewlistdelegate.cpp
    previewselectdialog.cpp
    progressbarpainter.cpp
    properties/downloadedpiecesbar.cpp
    properties/peerlistsortmodel.cpp
    properties/peerlistwidget.cpp
    properties/peersadditiondialog.cpp
    properties/pieceavailabilitybar.cpp
    properties/piecesbar.cpp
    properties/propertieswidget.cpp
    properties/proptabbar.cpp
    properties/speedplotview.cpp
    properties/speedwidget.cpp
    raisedmessagebox.cpp
    rss/articlelistwidget.cpp
    rss/automatedrssdownloader.cpp
    rss/feedlistwidget.cpp
    rss/htmlbrowser.cpp
    rss/rssfeeddialog.cpp
    rss/rsswidget.cpp
    search/searchjobwidget.cpp
    search/searchpluginselectdialog.cpp
    search/searchpluginsourcedialog.cpp
    search/searchsortmodel.cpp
    search/searchwidget.cpp
    shutdownconfirmdialog.cpp
    speedlimitdialog.cpp
    statsdialog.cpp
    statusbar.cpp
    torrentcategorydialog.cpp
    torrentcontentfiltermodel.cpp
    torrentcontentitemdelegate.cpp
    torrentcontentlayoutdialog.cpp
    torrentcontentlayoutmodel.cpp
    torrentcontentmodel.cpp
    torrentcontentmodelfile.cpp
    torrentcontentmodelfolder.cpp
    torrentcontentmodelitem.cpp
    torrentcontentwidget.cpp
    torrentcreatordialog.cpp
    torrentoptionsdialog.cpp
    torrentsharelimitswidget.cpp
    torrenttagsdialog.cpp
    trackerentriesdialog.cpp
    trackerlist/trackerlistitemdelegate.cpp
    trackerlist/trackerlistmodel.cpp
    trackerlist/trackerlistsortmodel.cpp
    trackerlist/trackerlistwidget.cpp
    trackersadditiondialog.cpp
    transferlistdelegate.cpp
    transferlistfilters/basefilterwidget.cpp
    transferlistfilters/categoryfiltermodel.cpp
    transferlistfilters/categoryfilterproxymodel.cpp
    transferlistfilters/categoryfilterwidget.cpp
    transferlistfilters/statusfilterwidget.cpp
    transferlistfilters/tagfiltermodel.cpp
    transferlistfilters/tagfilterproxymodel.cpp
    transferlistfilters/tagfilterwidget.cpp
    transferlistfilters/trackersfilterwidget.cpp
    transferlistfilters/trackerstatusfilterwidget.cpp
    transferlistfilterswidget.cpp
    transferlistfilterswidgetitem.cpp
    transferlistmodel.cpp
    transferlistsortmodel.cpp
    transferlistwidget.cpp
    tristateaction.cpp
    tristatewidget.cpp
    uithemedialog.cpp
    uithememanager.cpp
    uithemesource.cpp
    utils.cpp
    utils/keysequence.cpp
    watchedfolderoptionsdialog.cpp
    watchedfoldersmodel.cpp

    # generated .ui headers
    ${UI_HEADERS}
)

# sTorrent minimal interface: logic
target_sources(qbt_gui PRIVATE
    minimal/minimalutils.cpp
    minimal/minimalutils.h
    minimal/speedhistory.cpp
    minimal/speedhistory.h
    minimal/speedsamples.h
    minimal/speedtimeline.cpp
    minimal/speedtimeline.h
    minimal/torrentsummary.cpp
    minimal/torrentsummary.h
)

# sTorrent minimal interface: about dialog and version
target_sources(qbt_gui PRIVATE
    minimal/minimalaboutdialog.cpp
    minimal/minimalaboutdialog.h
    minimal/storrentversion.h
)

target_sources(qbt_gui INTERFACE about.qrc)

# sTorrent minimal interface: the main window, its model and its two views
target_sources(qbt_gui PRIVATE
    minimal/minimalfiltermodel.cpp
    minimal/minimalfiltermodel.h
    minimal/torrentcarddelegate.cpp
    minimal/torrentcarddelegate.h
    minimal/torrentlistview.cpp
    minimal/torrentlistview.h
    minimal/torrenttableview.cpp
    minimal/torrenttableview.h
)

# sTorrent: the details pane of the minimal interface
target_sources(qbt_gui PRIVATE
    minimal/detailsfilelist.cpp
    minimal/detailsfilelist.h
    minimal/detailsrowlist.cpp
    minimal/detailsrowlist.h
    minimal/detailstext.cpp
    minimal/detailstext.h
    minimal/sparkline.cpp
    minimal/sparkline.h
    minimal/speedchart.cpp
    minimal/speedchart.h
)

# sTorrent: the theme and the widget kit of the minimal interface
target_sources(qbt_gui PRIVATE
    minimal/minimaltheme.h
    minimal/minimaltheme.cpp
    minimal/widgets/badge.h
    minimal/widgets/badge.cpp
    minimal/widgets/banner.h
    minimal/widgets/banner.cpp
    minimal/widgets/cardframe.h
    minimal/widgets/cardframe.cpp
    minimal/widgets/checkrow.h
    minimal/widgets/elidedlabel.h
    minimal/widgets/infotip.h
    minimal/widgets/checkrow.cpp
    minimal/widgets/elidedlabel.cpp
    minimal/widgets/infotip.cpp
    minimal/widgets/emptystate.h
    minimal/widgets/emptystate.cpp
    minimal/widgets/filterchip.h
    minimal/widgets/filterchip.cpp
    minimal/widgets/floatingactionbutton.h
    minimal/widgets/floatingactionbutton.cpp
    minimal/widgets/iconbutton.h
    minimal/widgets/iconbutton.cpp
    minimal/widgets/iconwidget.h
    minimal/widgets/iconwidget.cpp
    minimal/widgets/keyvaluelist.h
    minimal/widgets/keyvaluelist.cpp
    minimal/widgets/minimaldialog.h
    minimal/widgets/minimaldialog.cpp
    minimal/widgets/minimalmenu.h
    minimal/widgets/minimalmenu.cpp
    minimal/widgets/pillbutton.h
    minimal/widgets/pillbutton.cpp
    minimal/widgets/searchfield.h
    minimal/widgets/searchfield.cpp
    minimal/widgets/segmentedcontrol.h
    minimal/widgets/segmentedcontrol.cpp
    minimal/widgets/speeddial.h
    minimal/widgets/speeddial.cpp
    minimal/widgets/switchbutton.h
    minimal/widgets/switchbutton.cpp
    minimal/widgets/themedlabel.h
    minimal/widgets/themedlabel.cpp
    minimal/widgets/thinprogressbar.h
    minimal/widgets/thinprogressbar.cpp
    minimal/widgets/toastwidget.h
    minimal/widgets/toastwidget.cpp
)
target_sources(qbt_gui INTERFACE minimal/resources/minimal.qrc)

option(STORRENT_GALLERY "Build storrent_gallery, a development tool that renders the minimal widgets to PNG files" OFF)
if (STORRENT_GALLERY)
    add_subdirectory(minimal/gallery)
endif()
# sTorrent: end of the theme and widget kit block

# sTorrent: dialogs of the minimal interface that have no stub in the lists above
target_sources(qbt_gui PRIVATE
    minimal/minimaladdtorrentdialog.cpp
    minimal/minimaladdtorrentdialog.h
    minimal/minimalshutdowndialog.cpp
    minimal/minimalshutdowndialog.h
)
# sTorrent: end of the dialogs block

# UI headers will be generated in ${CMAKE_CURRENT_BINARY_DIR}
target_include_directories(qbt_gui PRIVATE ${CMAKE_CURRENT_BINARY_DIR})

target_link_libraries(qbt_gui
    PRIVATE
        qbt_base
    PUBLIC
        Qt::Gui
        Qt::Widgets
)

if (DBUS)
    target_sources(qbt_gui PRIVATE
        notifications/dbusnotifier.h
        notifications/dbusnotifier.cpp
        notifications/dbusnotificationsinterface.h
        notifications/dbusnotificationsinterface.cpp
        powermanagement/inhibitordbus.h
        powermanagement/inhibitordbus.cpp
    )
endif()

if (PLUGINS)
    qt_wrap_ui(PLUGINS_UI_HEADERS plugins/pluginsdialog.ui)

    target_sources(qbt_gui PRIVATE
        plugins/pluginsdialog.h
        plugins/pluginsdialog.cpp
        ${PLUGINS_UI_HEADERS}
    )
endif()

if (STACKTRACE)
    qt_wrap_ui(STACKTRACE_UI_HEADERS stacktracedialog.ui)

    target_sources(qbt_gui PRIVATE
        stacktracedialog.h
        stacktracedialog.cpp
        ${STACKTRACE_UI_HEADERS}
    )
endif()

if (CMAKE_SYSTEM_NAME STREQUAL "Darwin")
    target_sources(qbt_gui PRIVATE
        macosdockbadge/badger.h
        macosdockbadge/badger.mm
        macosdockbadge/badgeview.h
        macosdockbadge/badgeview.mm
        macosshiftclickhandler.cpp
        macosshiftclickhandler.h
        macosstatusitem/itemview.h
        macosstatusitem/itemview.mm
        macosstatusitem/statusitem.h
        macosstatusitem/statusitem.mm
        macutilities.h
        macutilities.mm
        powermanagement/inhibitormacos.cpp
        powermanagement/inhibitormacos.h
        programupdater.cpp
        programupdater.h
    )
    target_link_libraries(qbt_gui PRIVATE
        objc
        "-framework UserNotifications"
    )
endif()

if (CMAKE_SYSTEM_NAME STREQUAL "Windows")
    target_sources(qbt_gui PRIVATE
        powermanagement/inhibitorwindows.h
        powermanagement/inhibitorwindows.cpp
        programupdater.h
        programupdater.cpp
    )
endif()

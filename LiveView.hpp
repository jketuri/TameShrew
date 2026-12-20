
#ifndef _js_LiveView_hpp
#define _js_LiveView_hpp

#include <OpenThreads/Condition>
#include <OpenThreads/Mutex>
#include <OpenThreads/Thread>
#include <osg/CoordinateSystemNode>
#include <osg/Group>
#include <osg/Image>
#include <osg/ImageUtils>
#include <osg/NodeCallback>
#include <osg/Switch>
#include <osg/ImageStream>
#include <osg/Texture2D>
#include <osg/TextureRectangle>
#include <osgART/CameraConfiguration>
#include <osgART/Foundation>
#include <osgART/PluginManager>
#include <osgART/Target>
#include <osgART/TargetCallback>
#include <osgART/TrackerCallback>
#include <osgART/TrackerUtils>
#include <osgART/Utils>
#include <osgART/Video>
#include <osgART/VideoCallback>
#include <osgART/VideoConfiguration>
#include <osgART/VideoGeode>
#include <osgART/VideoLayer>
#include <osgART/VideoStream>
#include <osgART/VisualTracker>
#include <osgDB/FileUtils>
#include <osgDB/ReadFile>
#include <osgDB/WriteFile>
#include <osgEarth/AnnotationData>
#include <osgEarth/AnnotationRegistry>
#include <osgEarth/AutoClipPlaneHandler>
#include <osgEarth/Color>
#include <osgEarth/Common>
#include <osgEarth/Controls>
#include <osgEarth/DateTime>
#include <osgEarth/EarthManipulator>
#include <osgEarth/GeoData>
#include <osgEarth/GeoMath>
#include <osgEarth/LatLongFormatter>
#include <osgEarth/MGRSFormatter>
#include <osgEarth/MapNode>
#include <osgEarth/MouseCoordsTool>
#include <osgEarth/Notify>
#include <osgEarth/ScreenSpaceLayout>
#include <osgEarth/SimpleOceanLayer>
#include <osgEarth/Sky>
#include <osgEarth/SpatialReference>
#include <osgEarth/StringUtils>
#include <osgEarth/Viewpoint>
#include <osgEarth/XmlUtils>
#include <osgEarthDrivers/kml/KML>
#include <osgGA/TrackballManipulator>
#include <osgGA/FlightManipulator>
#include <osgGA/DriveManipulator>
#include <osgGA/KeySwitchMatrixManipulator>
#include <osgGA/StateSetManipulator>
#include <osgGA/AnimationPathManipulator>
#include <osgGA/TerrainManipulator>
#include <osgText/Text>
#include <osgUtil/Optimizer>
#include <osgViewer/Viewer>
#include <osgViewer/ViewerEventHandlers>

#include <signal.h>
#include <time.h>
#include <sys/stat.h>
#include <sys/timeb.h>
#include <iostream>
#include <mutex>
#include <vector>
#include "Datum.hpp"
#include "Garmin.hpp"
#include "NMEA.hpp"
#include "PlaybackVideo.hpp"
#include "SerialStream.hpp"
#include "SocketStream.hpp"
#include "USBFinder.hpp"
#include "USBStream.hpp"

using namespace common;
using namespace osg;
using namespace osgART;
using namespace osgGA;
using namespace osgDB;
using namespace osgEarth::Util;
using namespace osgEarth::Util::Controls;
using namespace osgViewer;
using namespace std;
// osgEarth 3 keeps most of its classes in namespace osgEarth directly
using osgEarth::AnnotationData;
using osgEarth::AnnotationRegistry;
using osgEarth::AutoClipPlaneCullCallback;
using osgEarth::Color;
using osgEarth::Contrib::MouseCoordsTool;
using osgEarth::Contrib::MouseCoordsLabelCallback;
using osgEarth::Config;
using osgEarth::ConfigSet;
using osgEarth::DateTime;
using osgEarth::GeoPoint;
using osgEarth::LatLongFormatter;
using osgEarth::MGRSFormatter;
using osgEarth::MapNode;
using osgEarth::SimpleOceanLayer;
using osgEarth::SkyNode;
using osgEarth::SpatialReference;
using osgEarth::Stringify;
using osgEarth::URI;
using osgEarth::Viewpoint;
using osgEarth::XmlDocument;
using osgEarth::trim;
class ImageData;
class LiveView;
class TrackData;
class VideoCallback;

typedef class Video *VIDEO;
typedef class VideoCallback *VIDEO_CALLBACK;

ostream& operator<<(ostream &out, const TrackData &trackData);

class ImageData
{

public:

    Video *video;
    string name;

};

class VideoCallback : public NodeCallback
{

public:

    VideoCallback(LiveView &liveView, Video *video, int videoIndex);
    virtual void operator()(Node *node, NodeVisitor *nodeVisitor);
    LiveView &liveView;
    ref_ptr<Video> video;
    ref_ptr<PlaybackVideo> playbackVideo;
    int videoIndex;
    osgDB::ofstream *videoListStream;
    Coordinates imageVesselCoordinates;
    bool imageVesselCoordinatesUpdated;

};

class LiveViewEventHandler : public GUIEventHandler
{

public:
    LiveView &liveView;

    LiveViewEventHandler(LiveView &liveView);

    bool handle(const GUIEventAdapter &eventAdapter, GUIActionAdapter &actionAdapter);

};

class GpsListenerThread : public OpenThreads::Thread
{

public:

    GpsListenerThread(LiveView &liveView);
    virtual ~GpsListenerThread();
    virtual void run();

private:

    LiveView &liveView;

};

class VesselUpdateCallback : public NodeCallback
{

public:

    LiveView &liveView;

    VesselUpdateCallback(LiveView &liveView);

    virtual void operator()(Node *node, NodeVisitor *nodeVisitor);

};

class LiveView
{

public:
    enum Action {action_normal_zoom_level, action_change_tether_mode, action_change_view, action_change_video_view, action_write_video_snapshots, action_record_pause, action_play_pause, action_stop, action_cue, action_rewind};
    static const char *actionNames[];
    static const char *actionKeys[];

    NMEA nmea;
    osgDB::ofstream *nmeaOutStream;
    ref_ptr<PlaybackVideo> *playbackVideos;
    VIDEO_CALLBACK *videoCallbacks;
    EarthManipulator *earthManipulator;
    Control *controlPanel;
    ref_ptr<SimpleOceanLayer> ocean;
    ref_ptr<SkyNode> sky;
    ref_ptr<osgEarth::MapNode> mapNode;
    // the GPS threads and the render thread both touch the vessel state
    std::recursive_mutex vesselMutex;
    bool vesselDirty;
    bool vesselAngleDirty;
    bool homeViewpointPending;
    bool tethered;
    ref_ptr<Switch> modelSwitch;
    ref_ptr<Switch> videoModelSwitch;
    ref_ptr<Switch> playbackVideoModelSwitch;
    ref_ptr<Vec3Array> normalArray;
    ref_ptr<MatrixTransform> vesselTransform;
    ref_ptr<MatrixTransform> vesselAngleTransform;
    ref_ptr<KeySwitchMatrixManipulator> keyswitchManipulator;
    ref_ptr<VideoLayer> monitorVideoLayer;
    ref_ptr<VideoLayer> playbackMonitorVideoLayer;
    Vec4 *darkBlue;
    GpsListenerThread *gpsListenerThread;
    Coordinates angleVesselCoordinates;
    Coordinates gpsVesselCoordinates;
    Coordinates lastVesselCoordinates;
    Coordinates vesselCoordinates;
    bool countedAngle;
    bool disableAudio;
    bool disableGPS;
    bool fixedNorth;
    bool fullZoneCircle;
    bool garmin;
    bool groundSpeedInKmh;
    bool recordNMEA;
    bool sceneryMode;
    bool showTracks;
    bool showingTracks;
    bool stopped;
    bool testing;
    bool useMGRS;
    bool useDMS;
    bool useDD;
    bool useTracker;
    bool recordVideoImages;
    int socketPort;
    string _video_name;
    string _tracker_name;
    string videoConfig;
    double angleSeconds;
    double lastTrackAngle;
    double vesselAngle;
    double vesselVelocity;
    double vesselZoneRadius;
    double trackAngle;
    double trackTimeRate;
    double trackToleranceSecs;
    string NMEADirectory;
    string dataDirectory;
    string databaseDirectory;
    string fontName;
    string gpsUsbDeviceGuid;
    string serialPortName;
    string socketHost;
    string vesselModel;
    unsigned int videoNumber;
    unsigned int viewNumber;
    unsigned int numberVideos;
    unsigned long usbPacketSize;
    uint16_t idVendor;
    uint16_t idProduct;
    streambuf *gpsBuffer;
    double garminSeconds;
    time_t garminTime;
    timeb angleTime;
    timeb gpsTime;

    void normalZoomLevel();
    void changeTetherMode();
    void changeView();
    void changeVideoView();
    void writeVideoSnapshots();
    void record();
    void play();
    void stop();
    void cue();
    void rewind();
    void addTexturedQuad(osgART::VideoGeode& geode, Image *image,
                         bool useTextureRectangle,
                         float width, float height,
                         float x, float y);
    Group* createImageBackground(Image *video);
    Group* createImageBackground(Image *video, VideoLayer *layer,
                                 float x, float y);
    void setupVideo();
    int addVideo(osg::Group *group, const string &usbDevice, int videoIndex);
    void readProperties();
    void readNMEA(const string &filePath);
    void extrapolateVesselCoordinates();
    bool relocateVessel(bool extraPolate);
    void applyVessel();
    Viewpoint tetherViewpoint();
    void setVesselAngle();
    void writeVideoImage(Video *video, string name, int videoIndex);
    void flipVideoImages();
    void flipVideoImages(const string &dirPath);
    void flipVideoImage(const string &filePath);
    int run(int argc, char **argv);
    void setupKeySwitchMatrixManipulator(Viewer &viewer, ArgumentParser &arguments);
    void setupApplicationUsage(ArgumentParser &arguments);
    void setupNMEA();
    Node *getVessel();
    void setupVessel();
    void openVideoListStreams();
    void closeVideoListStreams();
    LiveView();
    ~LiveView();

    static inline double knotsToKmh(double knots)
    {
        return knots * 1.8532;
    }

    static inline double toSeconds(timeb &time1, timeb &time2)
    {
      return (double)time1.time - (double)time2.time +
        (double)(time1.millitm - time2.millitm) / 1000.0;
    }

};

class GGA : public NMEASentence
{

public:

    LiveView &liveView;

    GGA(LiveView &liveView);

    void sentenceData(string &id, DATAFIELDS &dataFields, string &sentence);

};

class RMC : public NMEASentence
{

public:

    LiveView &liveView;

    RMC(LiveView &liveView);

    void sentenceData(string &id, DATAFIELDS &dataFields, string &sentence);

};

class VTG : public NMEASentence
{

public:

    LiveView &liveView;

    VTG(LiveView &liveView);

    void sentenceData(string &id, DATAFIELDS &dataFields, string &sentence);

};

class LiveViewPlaybackVideo : public PlaybackVideo
{

public:

    LiveView &liveView;

    LiveViewPlaybackVideo(LiveView &liveView);

    bool relocateVessel(const Coordinates &coordinates);

};
#endif


#include "LiveView.hpp"

#define KML_PUSHPIN_URL "http://demo.pelicanmapping.com/icons/pushpin_yellow.png"

#define VP_DURATION 4.5 // time to fly to a viewpoint

//------------------------------------------------------------------------

namespace
{

    // toggles a node in response to a control event (checkbox)
    class ToggleNodeHandler : public ControlEventHandler
    {
        observer_ptr<Node> _node;

        virtual void onValueChanged( class Control* control, bool value )
        {
            ref_ptr<Node> safeNode = _node.get();
            if ( safeNode.valid() ) {
                safeNode->setNodeMask( value ? ~0 : 0 );
            }
        }

    public:

        ToggleNodeHandler(Node* node) : _node(node) { }
    };

    // flies to a viewpoint in response to control event (click)
    class ClickViewpointHandler : public ControlEventHandler
    {
        LiveView &liveView;
        Viewpoint _vp;

        virtual void onClick( class Control* control )
        {
            liveView.earthManipulator->setViewpoint( _vp, VP_DURATION );
        }

    public:

        ClickViewpointHandler(LiveView &liveView, const Viewpoint &vp) : liveView(liveView), _vp(vp) {
        }
    };

}

//------------------------------------------------------------------------

/**
 * Creates UI controls that show the map coordinates under the mouse
 */
class MouseCoordsControlFactory
{
    LiveView &liveView;

public:
    MouseCoordsControlFactory(LiveView &liveView) : liveView(liveView) {
    }

    Control* create(MapNode*         mapNode,
                    osgViewer::View* view     ) const
    {
        // readout for coordinates under the mouse
        LabelControl* readout = new LabelControl();
        readout->setBackColor( Color(Color::Black, 0.8) );
        readout->setHorizAlign( Control::ALIGN_RIGHT );
        readout->setVertAlign( Control::ALIGN_BOTTOM );

        Formatter* formatter = 
            liveView.useMGRS ? (Formatter*)new MGRSFormatter(MGRSFormatter::PRECISION_1M, 0L, MGRSFormatter::USE_SPACES) :
            liveView.useDMS  ? (Formatter*)new LatLongFormatter(LatLongFormatter::FORMAT_DEGREES_MINUTES_SECONDS) :
            liveView.useDD   ? (Formatter*)new LatLongFormatter(LatLongFormatter::FORMAT_DECIMAL_DEGREES) :
            0L;

        MouseCoordsTool* mcTool = new MouseCoordsTool( mapNode );
        mcTool->addCallback( new MouseCoordsLabelCallback(readout, formatter) );
        view->addEventHandler( mcTool );

        return readout;
    }

};

//------------------------------------------------------------------------

namespace
{

    class SkySliderHandler : public ControlEventHandler
    {
        LiveView &liveView;

        virtual void onValueChanged( class Control* control, float value )
        {
            liveView.sky->setDateTime(DateTime(2011, 3, 6, value));
        }

    public:

        SkySliderHandler(LiveView &liveView) : liveView(liveView)
        {
        }
    };

}

/**
 * Creates a set of controls for manipulating the Sky model.
 */
class SkyControlFactory
{
    LiveView &liveView;

public:
    SkyControlFactory(LiveView &liveView) : liveView(liveView) {
    }

    Control *create(SkyNode*         sky,
                    osgViewer::View* view) const
    {
        HBox* skyBox = new HBox();
        skyBox->setChildVertAlign( Control::ALIGN_CENTER );
        skyBox->setChildSpacing( 10 );
        skyBox->setHorizFill( true );

        skyBox->addControl( new LabelControl("Time: ", 16) );

        HSliderControl* skySlider = skyBox->addControl(new HSliderControl( 0.0f, 24.0f, 18.0f ));
        skySlider->setBackColor( Color::Gray );
        skySlider->setHeight( 12 );
        skySlider->setHorizFill( true, 200 );
        skySlider->addEventHandler( new SkySliderHandler(liveView) );

        return skyBox;
    }

};

//------------------------------------------------------------------------

namespace
{

    class ChangeSeaLevel : public ControlEventHandler
    {
        LiveView &liveView;

        virtual void onValueChanged( class Control* control, float value )
        {
            liveView.ocean->setSeaLevel(value);
        }

    public:

        ChangeSeaLevel(LiveView &liveView) : liveView(liveView)
        {
        }

    };

    class ChangeMaxAltitude : public ControlEventHandler
    {
        LiveView &liveView;
        virtual void onValueChanged( class Control* control, float value )
        {
            liveView.ocean->setMaxAltitude(value);
        }
    public:
        ChangeMaxAltitude(LiveView &liveView) : liveView(liveView)
        {
        }

    };

    class ChangeOpacity : public ControlEventHandler
    {
        LiveView &liveView;
        virtual void onValueChanged( class Control* control, float value )
        {
            liveView.ocean->setOpacity(value);
        }
    public:
        ChangeOpacity(LiveView &liveView) : liveView(liveView)
        {
        }

    };

}

/**
 * Creates a set of controls for manipulating the Ocean surface model.
 */
class OceanControlFactory
{
    LiveView &liveView;

public:
    OceanControlFactory(LiveView &liveView) : liveView(liveView) {
    }

    Control *create(SimpleOceanLayer* ocean,
                    osgViewer::View*  view   ) const
    {
        VBox* main = new VBox();

        HBox* oceanBox1 = main->addControl(new HBox());
        oceanBox1->setChildVertAlign( Control::ALIGN_CENTER );
        oceanBox1->setChildSpacing( 10 );
        oceanBox1->setHorizFill( true );

        oceanBox1->addControl( new LabelControl("Sea Level: ", 16) );

        HSliderControl* mslSlider = oceanBox1->addControl(new HSliderControl( -250.0f, 250.0f, 0.0f ));
        mslSlider->setBackColor( Color::Gray );
        mslSlider->setHeight( 12 );
        mslSlider->setHorizFill( true, 200 );
        mslSlider->addEventHandler( new ChangeSeaLevel(liveView) );

        HBox* oceanBox2 = main->addControl(new HBox());
        oceanBox2->setChildVertAlign( Control::ALIGN_CENTER );
        oceanBox2->setChildSpacing( 10 );
        oceanBox2->setHorizFill( true );

        oceanBox2->addControl( new LabelControl("Max Altitude: ", 16) );

        HSliderControl* lfSlider = oceanBox2->addControl(new HSliderControl( 0.0f, 50000.0f, 25000.0f ));
        lfSlider->setBackColor( Color::Gray );
        lfSlider->setHeight( 12 );
        lfSlider->setHorizFill( true, 200 );
        lfSlider->addEventHandler( new ChangeMaxAltitude(liveView) );

        HBox* oceanBox3 = main->addControl(new HBox());
        oceanBox3->setChildVertAlign( Control::ALIGN_CENTER );
        oceanBox3->setChildSpacing( 10 );
        oceanBox3->setHorizFill( true );

        oceanBox3->addControl( new LabelControl("Opacity: ", 16) );

        HSliderControl* hfSlider = oceanBox3->addControl(new HSliderControl( 0.0f, 1.0f, 1.0f ));
        hfSlider->setBackColor( Color::Gray );
        hfSlider->setHeight( 12 );
        hfSlider->setHorizFill( true, 200 );
        hfSlider->addEventHandler( new ChangeOpacity(liveView) );

        return main;
    }

};

//------------------------------------------------------------------------

namespace
{
    class AnnoControlBuilder : public osg::NodeVisitor
    {
        LiveView &liveView;

    public:
        AnnoControlBuilder(LiveView &liveView)
            : liveView(liveView), osg::NodeVisitor(osg::NodeVisitor::TRAVERSE_ALL_CHILDREN)
        {
            _grid = new osgEarth::Util::Controls::Grid();
            _grid->setHorizFill( true );
            _grid->setAbsorbEvents( true );
            _grid->setPadding( 5 );
            _grid->setBackColor( Color(Color::Black,0.5) );
        }

        void apply( osg::Node& node )
        {
            AnnotationData* data = dynamic_cast<AnnotationData*>( node.getUserData() );
            if ( data ) {
                ControlVector row;
                CheckBoxControl* cb = new CheckBoxControl( node.getNodeMask() != 0, new ToggleNodeHandler( &node ) );
                cb->setSize( 12, 12 );
                row.push_back( cb );
                std::string name = trim(data->getName());
                if ( name.empty() ) name = "<unnamed>";
                LabelControl* label = new LabelControl( name, 14.0f );
                unsigned relDepth = osg::clampAbove(3u, (unsigned int)this->getNodePath().size());
                label->setMargin(Gutter(0,0,0,(relDepth-3)*20));
                if ( data->getViewpoint() )
                    {
                        label->addEventHandler( new ClickViewpointHandler(liveView, *data->getViewpoint()) );
                        label->setActiveColor( Color::Blue );
                    }
                row.push_back( label );
                _grid->addControls( row );
            }
            traverse(node);
        }

        osgEarth::Util::Controls::Grid*             _grid;
    };
}

/**
 * Creates a UI Control reflecting all the named Annotations found in a
 * scene graph.
 */
class AnnotationGraphControlFactory
{
    LiveView &liveView;

public:
    AnnotationGraphControlFactory(LiveView &liveView) : liveView(liveView) {
    }

    Control*
    create(osg::Node*       graph,
           osgViewer::View* view) const
    {
        AnnoControlBuilder builder( liveView );
        if ( graph ) {
            graph->accept( builder );
        }

        return builder._grid;
    }

};

//------------------------------------------------------------------------

namespace
{
    /**
     * Handler that dumps the current viewpoint out to the console.
     */
    class ViewpointHandler : public GUIEventHandler
    {
        LiveView &liveView;
        vector<Viewpoint> _viewpoints;

        bool handle( const GUIEventAdapter& ea, GUIActionAdapter& aa )
        {
            if ( ea.getEventType() == ea.KEYDOWN ) {
                int index = (int)ea.getKey() - (int)'1';
                if ( index >= 0 && index < (int)_viewpoints.size() ) {
                    liveView.earthManipulator->setViewpoint( _viewpoints[index], VP_DURATION );
                }
                else if ( ea.getKey() == 'v' ) {
                    XmlDocument xml( liveView.earthManipulator->getViewpoint().getConfig() );
                    xml.store( cout );
                    cout << endl;
                }
                else if ( ea.getKey() == '?' ) {
                    liveView.controlPanel->setVisible( !liveView.controlPanel->visible() );
                }
                aa.requestRedraw();
            }
            return false;
        }

    public:
        ViewpointHandler(LiveView &liveView, const vector<osgEarth::Viewpoint>& viewpoints)
            : liveView(liveView), _viewpoints(viewpoints) { }
    };

}

/**
 * Creates a UI Control with a list of clickable viewpoints.
 */
class ViewpointControlFactory
{
public:
    LiveView &liveView;

    ViewpointControlFactory(LiveView &liveView) : liveView(liveView) {
    }

    Control*
    create(const std::vector<Viewpoint>& viewpoints,
           osgViewer::View*              view) const
    {
        osgEarth::Util::Controls::Grid* grid = 0L;

        if ( viewpoints.size() > 0 ) {
            // the viewpoint container:
            grid = new osgEarth::Util::Controls::Grid();
            grid->setChildSpacing( 0 );
            grid->setChildVertAlign( Control::ALIGN_CENTER );

            for( unsigned i = 0; i < viewpoints.size(); ++i ) {
                const Viewpoint& vp = viewpoints[i];
                Control* num = new LabelControl(Stringify() << (i+1), 16.0f, osg::Vec4f(1,1,0,1));
                num->setPadding( 4 );
                grid->setControl( 0, i, num );

                const std::string vpName = vp.name().get();
                Control* vpc = new LabelControl(vpName.empty() ? "<no name>" : vpName, 16.0f);
                vpc->setPadding( 4 );
                vpc->setHorizFill( true );
                vpc->setActiveColor( Color::Blue );
                vpc->addEventHandler( new ClickViewpointHandler(liveView, vp));
                grid->setControl( 1, i, vpc );
            }

            view->addEventHandler( new ViewpointHandler(liveView, viewpoints) );
        }

        return grid;
    }

};

//------------------------------------------------------------------------

namespace
{

    class ActionHandler : public ControlEventHandler
    {
        LiveView &liveView;
        const enum LiveView::Action _action;

        virtual void onClick( class Control* control )
        {
            switch (_action) {
            case LiveView::action_normal_zoom_level:
                liveView.normalZoomLevel();
                break;
            case LiveView::action_change_tether_mode:
                liveView.changeTetherMode();
                break;
            case LiveView::action_change_view:
                liveView.changeView();
                break;
            case LiveView::action_change_video_view:
                liveView.changeVideoView();
                break;
            case LiveView::action_write_video_snapshots:
                liveView.writeVideoSnapshots();
                break;
            case LiveView::action_record_pause:
                liveView.record();
                break;
            case LiveView::action_play_pause:
                liveView.play();
                break;
            case LiveView::action_stop:
                liveView.stop();
                break;
            case LiveView::action_cue:
                liveView.cue();
                break;
            case LiveView::action_rewind:
                liveView.rewind();
                break;
            }
        }

    public:

        ActionHandler(LiveView &liveView, const LiveView::Action action) : liveView(liveView), _action(action) {
        }
    };

    class ActionEventHandler : public GUIEventHandler
    {
        LiveView &liveView;

        bool handle( const GUIEventAdapter& ea, GUIActionAdapter& aa )
        {
            if ( ea.getEventType() == ea.PUSH && liveView.videoNumber > 0 ) {
                float left = (ea.getXnormalized() + 1.0f) / 2.0f * (float)liveView.playbackVideos[liveView.videoNumber - 1]->getStream()->s() / 4.0f,
                    right = left + ((float)liveView.playbackVideos[liveView.videoNumber - 1]->getStream()->s() / 2.0f),
                    bottom = (ea.getYnormalized() + 1.0f) / 2.0f * (float)liveView.playbackVideos[liveView.videoNumber - 1]->getStream()->t() / 4.0f,
                    top = bottom + ((float)liveView.playbackVideos[liveView.videoNumber - 1]->getStream()->t() / 2.0f);
                cout << "left=" << left << ",right=" << right << ",bottom=" << bottom << ",top=" << top << endl;
                VideoLayer* imageBackground = (VideoLayer *)liveView.playbackVideoModelSwitch->getChild(liveView.videoNumber);
                imageBackground->setProjectionMatrixAsOrtho2D(left, right, bottom, top);
                aa.requestRedraw();
            }
            return false;
        }

    public:
        ActionEventHandler(LiveView &liveView)
            : liveView(liveView) { }
    };

}

class ActionControlFactory
{
public:
    LiveView &liveView;

    ActionControlFactory(LiveView &liveView) : liveView(liveView) {
    }

    Control*
    create(const LiveView::Action* actions,
           const unsigned actionCount,
           osgViewer::View*              view) const
    {
        osgEarth::Util::Controls::Grid* grid = NULL;

        // the action container:
        grid = new osgEarth::Util::Controls::Grid();
        grid->setChildSpacing( 0 );
        grid->setChildVertAlign( Control::ALIGN_CENTER );

        for( unsigned i = 0; i < actionCount; ++i ) {
            Control* key = new LabelControl(LiveView::actionKeys[i], 16.0f, osg::Vec4f(1,1,0,1));
            key->setPadding( 4 );
            grid->setControl( 0, i, key );

            Control* bc = new LabelControl(LiveView::actionNames[i], 16.0f);
            bc->setPadding( 4 );
            bc->setHorizFill( true );
            bc->setActiveColor( Color::Blue );
            bc->addEventHandler( new ActionHandler(liveView, actions[i]));
            grid->setControl( 1, i, bc );
        }

        view->addEventHandler( new ActionEventHandler(liveView) );

        return grid;
    }

};

//------------------------------------------------------------------------

VideoCallback::VideoCallback(LiveView &liveView, Video *video, int videoIndex) : liveView(liveView), video(video), videoIndex(videoIndex), videoListStream(NULL), imageVesselCoordinatesUpdated(false)
{
}

void VideoCallback::operator()(Node *node, NodeVisitor *nodeVisitor)
{
    // osgART does not update the videos on its own: grab the new frames here,
    // before the tracker (which is nested in this callback) looks at them
    video->update(nodeVisitor);
    if (playbackVideo.valid()) {
        playbackVideo->update(nodeVisitor);
    }
    if (imageVesselCoordinatesUpdated) {
        Coordinates coordinates;
        {
            std::lock_guard<std::recursive_mutex> lock(liveView.vesselMutex);
            coordinates = imageVesselCoordinates;
        }
        time_t timer = 0;
        if (liveView.garminSeconds != 0.0) {
            timer = (time_t)liveView.garminTime + (time_t)liveView.garminSeconds;
        } else {
            time(&timer);
        }
        struct tm *tm = gmtime(&timer);
        stringstream nameStream;
        nameStream << (1900 + tm->tm_year) << "-" << (tm->tm_mon + 1) << "-" << tm->tm_mday << "_" << tm->tm_hour << "_" << tm->tm_min << "_" << tm->tm_sec << "_lat_" << coordinates.y << "_lon_" << coordinates.x;
        string name = nameStream.str();
        Support::findAndReplace(name, ".", "-");
        imageVesselCoordinatesUpdated = false;
        liveView.writeVideoImage(video.get(), name + "." + IMAGE_FILE_TYPE, videoIndex);
    }
    this->NodeCallback::operator()(node, nodeVisitor);
}
LiveViewEventHandler::LiveViewEventHandler(LiveView &liveView) : liveView(liveView)
{
}

bool LiveViewEventHandler::handle(const GUIEventAdapter &eventAdapter, GUIActionAdapter &actionAdapter) {
    (void)&actionAdapter;
    switch (eventAdapter.getEventType()) {
    case GUIEventAdapter::KEYDOWN: {
        switch (eventAdapter.getKey()) {
        case 'a':
            liveView.normalZoomLevel();
            break;
        case 'd':
            liveView.changeTetherMode();
            break;
        case 'g':
            liveView.changeVideoView();
            break;
        case 'o':
            liveView.record();
            break;
        case 'n':
            liveView.writeVideoSnapshots();
            break;
        case 'p':
            liveView.play();
            break;
        case 'q':
            liveView.stop();
            break;
        case 'r':
            liveView.changeView();
            break;
        }
        default:
            break;
    }
    }
    return false;
}

class LiveViewGarmin : public Garmin
{
    LiveView &liveView;

protected:

    void pvtData(D800_Pvt_Data_Type &pvtData)
    {
#ifdef DEBUG
        cout << "pvtData alt=" << pvtData.alt << ", epe=" << pvtData.epe << ", eph=" << pvtData.eph << ", epv=" << pvtData.epv << ", fix=" << pvtData.fix << ", tow=" << pvtData.tow << ", lon=" << pvtData.posn.lon << ", lat=" << pvtData.posn.lat << ", east=" << pvtData.east << ", north=" << pvtData.north << ", up=" << pvtData.up << ", msl_hght=" << pvtData.msl_hght << ", leap_scnds=" << pvtData.leap_scnds << ", wn_days=" << pvtData.wn_days << endl;
#endif
        if (pvtData.fix == DIM_2D || pvtData.fix == DIM_3D) {
            std::lock_guard<std::recursive_mutex> lock(liveView.vesselMutex);
            liveView.gpsVesselCoordinates.x = 180.0 * (pvtData.posn.lon / Support::PI);
            liveView.gpsVesselCoordinates.y = 180.0 * (pvtData.posn.lat / Support::PI);
            if (pvtData.fix == DIM_3D) {
                liveView.gpsVesselCoordinates.z = pvtData.alt + pvtData.msl_hght;
            }
            double velocityMetersInSecond = sqrt(pvtData.east * pvtData.east + pvtData.north * pvtData.north);
            liveView.vesselVelocity = velocityMetersInSecond * 60.0 * 60.0 / 1000.0;
            liveView.garminSeconds = (double)pvtData.wn_days * 24.0 * 60.0 * 60.0 + pvtData.tow - (double)pvtData.leap_scnds;
            liveView.relocateVessel(false);
        }
    }

public:

    LiveViewGarmin(LiveView &liveView) : liveView(liveView)
    {
    }

};

GpsListenerThread::GpsListenerThread(LiveView &liveView) : liveView(liveView)
{
}

GpsListenerThread::~GpsListenerThread()
{
}

void GpsListenerThread::run()
{
    try {
        cout << "GpsListenerThread beginning" << endl;
        iostream gpsStream(liveView.gpsBuffer);
        if (liveView.garmin) {
            LiveViewGarmin liveViewGarmin(liveView);
            liveViewGarmin.readInputOutputStream(gpsStream, NULL);
        } else {
            liveView.nmea.readInputStream(gpsStream, NULL);
        }
        cout << "GpsListenerThread ending" << endl;
    }
    catch (string *message) {
        cout << "GpsListenerThread: " << *message << endl;
        delete message;
        return;
    }
}

GGA::GGA(LiveView &liveView) : liveView(liveView)
{
}

// Global Positioning System Fix Data
void GGA::sentenceData(string &id, DATAFIELDS &dataFields, string &sentence)
{
    std::lock_guard<std::recursive_mutex> lock(liveView.vesselMutex);
    (void)&id;
    (void)&sentence;
#ifdef DEBUG
    cout << "GGA" << endl;
#endif
    if (dataFields.size() < 9 ||
        dataFields[3].length() < 4 || dataFields[4].length() < 1 ||
        dataFields[1].length() < 3 || dataFields[2].length() < 1 ||
        dataFields[8].length() < 1) {
        return;
    }
    string timeOfFix = dataFields[0];
    liveView.gpsVesselCoordinates.x = parseLongitude(dataFields[3], dataFields[4]);
    liveView.gpsVesselCoordinates.y = parseLatitude(dataFields[1], dataFields[2]);
    liveView.gpsVesselCoordinates.z = atof(dataFields[8].c_str());
    if (liveView.relocateVessel(false) && liveView.recordNMEA) {
        *liveView.nmeaOutStream << sentence << endl;
    }
#ifdef DEBUG
    cout << "GGA done" << endl;
#endif
}

RMC::RMC(LiveView &liveView) : liveView(liveView)
{
}

// Recommended Minimum Specific GPS/Transit Data
void RMC::sentenceData(string &id, DATAFIELDS &dataFields, string &sentence)
{
    std::lock_guard<std::recursive_mutex> lock(liveView.vesselMutex);
    (void)&sentence;
#ifdef DEBUG
    cout << "RMC" << endl;
    cout << "size=" << dataFields.size() << endl;
    cout << "dataFields=" << dataFields << endl;
#endif
    if (dataFields.size() < 9 ||
        dataFields[4].length() < 4 || dataFields[5].length() < 1 ||
        dataFields[2].length() < 3 || dataFields[3].length() < 1 ||
        dataFields[6].length() < 1) {
        return;
    }
    (void)&id;
    string timeOfFix = dataFields[0];
    liveView.gpsVesselCoordinates.x = parseLongitude(dataFields[4], dataFields[5]);
    liveView.gpsVesselCoordinates.y = parseLatitude(dataFields[2], dataFields[3]);
    liveView.vesselVelocity = liveView.groundSpeedInKmh ? atof(dataFields[6].c_str()) :
        liveView.knotsToKmh(atof(dataFields[6].c_str()));
    if (!liveView.countedAngle) {
        double trackAngle = PI / 2.0 - Support::toRadians(atof(dataFields[7].c_str()));
        if (trackAngle < 0.0) {
            trackAngle += 2.0 * PI;
        }
        liveView.lastTrackAngle = liveView.trackAngle;
        liveView.trackAngle = trackAngle;
    }
    string dateOfFix = dataFields[8];
#ifdef DEBUG
    cout << "RMC: liveView.vesselVelocity=" << liveView.vesselVelocity << endl;
#endif
    if (liveView.relocateVessel(false) && liveView.recordNMEA) {
        *liveView.nmeaOutStream << sentence << endl;
    }
}

VTG::VTG(LiveView &liveView) : liveView(liveView)
{
}

// Track Made Good and Ground Speed
void VTG::sentenceData(string &id, DATAFIELDS &dataFields, string &sentence)
{
    std::lock_guard<std::recursive_mutex> lock(liveView.vesselMutex);
    (void)&sentence;
#ifdef DEBUG
    cout << "VTG" << endl;
    cout << "size=" << dataFields.size() << endl;
    cout << "dataFields=" << dataFields << endl;
#endif
    if (dataFields.size() < 8 ||
        dataFields[0].length() < 1 ||
        dataFields[2].length() < 1 ||
        dataFields[6].length() < 1) {
        return;
    }
    (void)&id;
    double trueBearing = Support::toRadians(atof(dataFields[0].c_str())),
        magneticTrackMadeGood = atof(dataFields[2].c_str());
    (void)&trueBearing;
    (void)&magneticTrackMadeGood;
    liveView.vesselVelocity = liveView.groundSpeedInKmh ? atof(dataFields[6].c_str()) : liveView.knotsToKmh(atof(dataFields[6].c_str()));
#ifdef DEBUG
    cout << "VTG: liveView.vesselVelocity=" << liveView.vesselVelocity << endl;
#endif
}

LiveViewPlaybackVideo::LiveViewPlaybackVideo(LiveView &liveView) : liveView(liveView)
{
}

bool LiveViewPlaybackVideo::relocateVessel(const Coordinates &coordinates)
{
    liveView.gpsVesselCoordinates = coordinates;
    return liveView.relocateVessel(false);
}

VesselUpdateCallback::VesselUpdateCallback(LiveView &liveView) : liveView(liveView)
{
}

void VesselUpdateCallback::operator()(Node *node, NodeVisitor *nodeVisitor)
{
    liveView.relocateVessel(true);
    liveView.applyVessel();
    traverse(node, nodeVisitor);
}

const char *LiveView::actionNames[] = {"Normal zoom level", "Change tether mode", "Change view", "Change video view", "Write video snapshots", "Record/Pause", "Play/Pause", "Stop", "Cue", "Rewind"};
const char *LiveView::actionKeys[] = {"a", "d", "r", "g", "n", "o", "p", "q", "u", "i"};

void LiveView::normalZoomLevel()
{
    if (videoNumber > 0) {
        VideoLayer* imageBackground = (VideoLayer *)playbackVideoModelSwitch->getChild(videoNumber);
        osg::Image *image = playbackVideos[videoNumber - 1]->getStream();
        imageBackground->setProjectionMatrixAsOrtho2D(0.0f, (float)image->s(), 0.0f, (float)image->t());
    }
}

Viewpoint LiveView::tetherViewpoint()
{
    Viewpoint viewpoint;
    viewpoint.setNode(vesselTransform.get());
    viewpoint.heading() = osgEarth::Angle(0.0, osgEarth::Units::DEGREES);
    viewpoint.pitch() = osgEarth::Angle(-89.0, osgEarth::Units::DEGREES);
    viewpoint.range() = osgEarth::Distance(1344.1420285, osgEarth::Units::METERS);
    return viewpoint;
}

void LiveView::changeTetherMode()
{
    if (earthManipulator->isTethering()) {
        tethered = false;
        earthManipulator->clearViewpoint();
    } else {
        tethered = true;
        earthManipulator->setViewpoint(tetherViewpoint(), VP_DURATION);
    }
}
void LiveView::changeView()
{
    if (viewNumber != 0) {
        modelSwitch->setValue(viewNumber, false);
    }
    if (viewNumber < 2) {
        viewNumber++;
    }
    else {
        viewNumber = 1;
    }
    modelSwitch->setValue(viewNumber, true);
}

void LiveView::changeVideoView()
{
    if (videoNumber < numberVideos) {
        videoNumber++;
    }
    else {
        videoNumber = 0;
    }
    if (modelSwitch->getValue(2)) {
        playbackVideoModelSwitch->setSingleChildOn(videoNumber);
    } else {
        videoModelSwitch->setSingleChildOn(videoNumber);
    }
}

void LiveView::writeVideoSnapshots()
{
    for (unsigned int videoIndex = 0; videoIndex < numberVideos; videoIndex++) {
        videoCallbacks[videoIndex]->imageVesselCoordinatesUpdated = true;
    }
}

void LiveView::record()
{
    recordVideoImages ^= true;
}

void LiveView::play()
{
    if (viewNumber == 2) {
        for (unsigned int videoIndex = 0; videoIndex < numberVideos; videoIndex++) {
            if (playbackVideos[videoIndex]->getPlaybackStatus() == ImageStream::PLAYING) {
                playbackVideos[videoIndex]->pause();
            } else {
                playbackVideos[videoIndex]->play();
            }
        }
    }
}

void LiveView::stop()
{
    if (viewNumber == 2) {
        for (unsigned int videoIndex = 0; videoIndex < numberVideos; videoIndex++) {
            playbackVideos[videoIndex]->rewind();
        }
    }
}
void LiveView::cue()
{
}

void LiveView::rewind()
{
}

void LiveView::addTexturedQuad(osgART::VideoGeode& geode, Image *image,
                               bool useTextureRectangle,
                               float width, float height,
                               float x, float y)
{
    // osgART::VideoGeode does not bind the video to a texture, do it here
    float maxU(1.0);
    float maxV(1.0);
    ref_ptr<Texture> texture;
    if (useTextureRectangle) {
        maxU = width;
        maxV = height;
        texture = new TextureRectangle(image);
    } else {
        // non power of two sizes are fine with any current OpenGL
        Texture2D *texture2D = new Texture2D(image);
        texture2D->setResizeNonPowerOfTwoHint(false);
        texture2D->setFilter(Texture::MIN_FILTER, Texture::LINEAR);
        texture2D->setFilter(Texture::MAG_FILTER, Texture::LINEAR);
        texture2D->setWrap(Texture::WRAP_S, Texture::CLAMP_TO_EDGE);
        texture2D->setWrap(Texture::WRAP_T, Texture::CLAMP_TO_EDGE);
        texture = texture2D;
    }
    texture->setDataVariance(osg::Object::DYNAMIC);
    osg::Geometry* geometry = new osg::Geometry();
    osg::Vec3Array* vcoords = new osg::Vec3Array();
    geometry->setVertexArray(vcoords);
    osg::Vec2Array* tcoords = new osg::Vec2Array();
    geometry->setTexCoordArray(0, tcoords);
    vcoords->push_back(osg::Vec3(x, y, 0.0f));
    vcoords->push_back(osg::Vec3(x + width, y, 0.0f));
    vcoords->push_back(osg::Vec3(x + width, y + height, 0.0f));
    vcoords->push_back(osg::Vec3(x,  y + height, 0.0f));
    tcoords->push_back(osg::Vec2(0.0f, maxV));
    tcoords->push_back(osg::Vec2(maxU, maxV));
    tcoords->push_back(osg::Vec2(maxU, 0.0f));
    tcoords->push_back(osg::Vec2(0.0f, 0.0f));
    osg::Vec4Array* colors = new osg::Vec4Array();
    colors->push_back(osg::Vec4(1.0f, 1.0f, 1.0f, 1.0f));
    geometry->setColorArray(colors, osg::Array::BIND_OVERALL);
    geometry->addPrimitiveSet(new osg::DrawArrays(osg::PrimitiveSet::QUADS, 0, 4));
    StateSet *stateSet = geometry->getOrCreateStateSet();
    stateSet->setTextureAttributeAndModes(0, texture.get(), StateAttribute::ON);
    stateSet->setMode(GL_LIGHTING, StateAttribute::OFF | StateAttribute::PROTECTED);
    stateSet->setMode(GL_CULL_FACE, StateAttribute::OFF);
    geode.addDrawable(geometry);
}

Group* LiveView::createImageBackground(Image *image) {
    return createImageBackground(image, NULL, 0.0, 0.0);
}

Group* LiveView::createImageBackground(Image *image, VideoLayer *layer,
                                       float x, float y) {
    if (layer == NULL) {
        layer = new VideoLayer();
        layer->setProjectionMatrixAsOrtho2D(0.0, (double)image->s(), 0.0, (double)image->t());
    }
#ifdef WIN32
    const bool useTextureRectangle = true;
    VideoGeode *_geode = new VideoGeode(image, VideoGeode::USE_TEXTURE_RECTANGLE);
#else
    const bool useTextureRectangle = false;
    VideoGeode *_geode = new VideoGeode(image, VideoGeode::USE_TEXTURE_2D);
#endif
    addTexturedQuad(*_geode, image, useTextureRectangle, image->s(), image->t(), x, y);
    layer->addChild(_geode);
    return layer;
}

void LiveView::setupVideo() {
    // preload the ARToolKit 5 video and tracker plugin of osgART
    if (!PluginManager::instance()->load("osgart_artoolkit5")) {
        osg::notify(osg::FATAL) << "Failed to load the osgart_artoolkit5 plugin!" << endl;
    }
    _video_name = "osgart_video_artoolkit5";
    _tracker_name = "osgart_tracker_artoolkit5";
    videoCallbacks = new VIDEO_CALLBACK[numberVideos];
    memset(videoCallbacks, 0, numberVideos * sizeof(VIDEO_CALLBACK));
    playbackVideos = new ref_ptr<PlaybackVideo>[numberVideos];
}

int LiveView::addVideo(osg::Group *group, const string &usbDevice, int videoIndex) {
    // Load a video plugin.
#ifdef DEBUG
    cout << "adding osgart video " << videoIndex << endl;
#endif
    ref_ptr<Video> video
        = dynamic_cast<Video *>(PluginManager::instance()->get(_video_name));
    if (!video.valid()) {
        osg::notify(osg::FATAL) << "Failed to open video plugin!" << endl;
        return 1;
    }
    // each camera needs its own instance
    video = dynamic_cast<Video *>(video->clone(CopyOp::DEEP_COPY_ALL));
    if (!video.valid()) {
        // Without video an AR application can not work. Quit if none found.
        osg::notify(osg::FATAL) << "Could not initialize video plugin!" << endl;
        return 1;
    }
    VideoConfiguration *videoConfiguration = video->getOrCreateConfiguration();
    // the ARToolKit 5 configuration of the camera, see libARvideo
    string deviceconfig;
    if (!videoConfig.empty()) {
        // the videoConfig property: "{device}" stands for the found device
        deviceconfig = videoConfig;
        string::size_type pos = deviceconfig.find("{device}");
        if (pos != string::npos) {
            deviceconfig.replace(pos, 8, usbDevice);
        }
    } else if (usbDevice.compare(0, 5, "/dev/") == 0) {
        deviceconfig = "-module=V4L2 -dev=" + usbDevice;
    } else {
        deviceconfig = usbDevice;
    }
    videoConfiguration->config = deviceconfig;
    cout << "video " << videoIndex << " configuration: " << deviceconfig << endl;
    // Initialize the video. This will not yet start the video stream but will
    // get information about the format of the video which is essential
    // for the connected tracker
    if (!video->init()) {
        osg::notify(osg::FATAL) << "Could not open video " << videoIndex << " with '" << deviceconfig << "'" << endl;
        return 1;
    }
    VideoStream *videoStream = video->getStream();
#ifdef DEBUG
    cout << "opened osgart video " << videoIndex << endl;
#endif
    if (videoIndex == 0) {
        monitorVideoLayer = new VideoLayer();
        monitorVideoLayer->setProjectionMatrixAsOrtho2D(0.0, videoStream->s() * 3.0, 0.0, videoStream->t() * 3.0);
        monitorVideoLayer->getOrCreateStateSet()->setRenderBinDetails(0, "RenderBin");
        videoModelSwitch->addChild(monitorVideoLayer.get());
        playbackMonitorVideoLayer = new VideoLayer();
        playbackMonitorVideoLayer->setProjectionMatrixAsOrtho2D(0.0, videoStream->s() * 3.0, 0.0, videoStream->t() * 3.0);
        playbackMonitorVideoLayer->getOrCreateStateSet()->setRenderBinDetails(0, "RenderBin");
        playbackVideoModelSwitch->addChild(playbackMonitorVideoLayer.get());
    }
    ref_ptr<VisualTracker> tracker;
    if (videoIndex == 0 && useTracker) {
        ref_ptr<MatrixTransform> arTransform = new MatrixTransform();
        tracker = dynamic_cast<VisualTracker *>(PluginManager::instance()->get(_tracker_name));
        if (!tracker.valid()) {
            // Without tracker an AR application can not work. Quit if none found.
            osg::notify(osg::FATAL) << "Could not initialize tracker plugin!" << endl;
            return 1;
        }
        // get the camera calibration object and load a calibration file
        ref_ptr<CameraConfiguration> cameraConfiguration = tracker->getOrCreateCameraConfiguration();
        if (!cameraConfiguration->load(string("data/camera_para.dat"))) {
            // the calibration file was non-existing or couldn't be loaded
            osg::notify(osg::FATAL) << "Non existing or incompatible calibration file" << endl;
            return 1;
        }
        ref_ptr<Target> target = tracker->addTarget("single;data/patt.hiro;80;0;0");
        if (!target.valid()) {
            // Without a target an AR application can not work. Quit if none found.
            osg::notify(osg::FATAL) << "Could not add target!" << endl;
            return 1;
        }
        target->setActive(true);
        // set the image source for the tracker
        tracker->setImage(videoStream);
        tracker->init();
        attachDefaultTargetCallbacks(arTransform.get(), target.get());
        arTransform->getOrCreateStateSet()->setRenderBinDetails(100, "RenderBin");
        ref_ptr<Group> videoBackground = createImageBackground(videoStream);
        videoBackground->getOrCreateStateSet()->setRenderBinDetails(0, "RenderBin");
        ref_ptr<Camera> camera = createBasicCamera(cameraConfiguration.get());
        camera->addChild(arTransform.get());
        camera->addChild(videoBackground.get());
        videoModelSwitch->addChild(camera.get());
    } else {
        ref_ptr<Group> videoBackground = createImageBackground(videoStream);
        videoBackground->getOrCreateStateSet()->setRenderBinDetails(0, "RenderBin");
        videoModelSwitch->addChild(videoBackground.get());
    }
    createImageBackground(videoStream, monitorVideoLayer.get(),
                          videoIndex % 2 == 0 ? 0.0 : videoStream->s() * 2,
                          videoIndex / 2 == 0 ? 0.0 : videoStream->t() * 2);
    stringstream dirStream;
    dirStream << dataDirectory << FILE_SEPARATOR << "video_" << videoIndex;
    string dir = dirStream.str();
    Support::makeDirs(dir);
    cout << "video write directory: " << dir << endl;
    ref_ptr<PlaybackVideo> playbackVideo = new LiveViewPlaybackVideo(*this);
    playbackVideos[videoIndex] = playbackVideo;
    playbackVideo->getOrCreateConfiguration()->config = dir;
    // show something with the size of the camera until images are recorded
    playbackVideo->setDefaultSize(videoStream->s(), videoStream->t());
    playbackVideo->init();
    ref_ptr<Group> videoBackground = createImageBackground(playbackVideo->getStream());
    videoBackground->getOrCreateStateSet()->setRenderBinDetails(0, "RenderBin");
    playbackVideoModelSwitch->addChild(videoBackground.get());
    createImageBackground(playbackVideo->getStream(), playbackMonitorVideoLayer.get(),
                          videoIndex % 2 == 0 ? 0.0 : playbackVideo->getStream()->s() * 2,
                          videoIndex / 2 == 0 ? 0.0 : playbackVideo->getStream()->t() * 2);
    // the callback keeps the videos alive and updates them in every frame
    VIDEO_CALLBACK videoCallback
        = new VideoCallback(*this, video.get(), videoIndex);
    videoCallback->playbackVideo = playbackVideo;
    videoCallbacks[videoIndex] = videoCallback;
    group->addEventCallback(videoCallback);
    if (tracker.valid()) {
        // nested in the video callback: runs after the video has been updated
        TrackerUpdateCallback::addOrSet(group, tracker.get());
        tracker->start();
    }
    video->start();
    return 0;
}
void LiveView::openVideoListStreams()
{
    for (unsigned int videoIndex = 0; videoIndex < numberVideos; videoIndex++) {
        stringstream nameStream;
        nameStream << dataDirectory << FILE_SEPARATOR << "video_" << videoIndex << ".txt";
        videoCallbacks[videoIndex]->videoListStream = new osgDB::ofstream(nameStream.str().c_str(), ios::app);
    }
}

void LiveView::closeVideoListStreams()
{
    for (unsigned int videoIndex = 0; videoIndex < numberVideos; videoIndex++) {
        if (videoCallbacks[videoIndex]->videoListStream != NULL) {
            videoCallbacks[videoIndex]->videoListStream->close();
            delete videoCallbacks[videoIndex]->videoListStream;
            videoCallbacks[videoIndex]->videoListStream = NULL;
        }
    }
}

LiveView::LiveView() : nmea(183), nmeaOutStream(NULL), videoCallbacks(NULL), earthManipulator(NULL), controlPanel(NULL), vesselDirty(false), vesselAngleDirty(false), homeViewpointPending(false), tethered(false), darkBlue(NULL), gpsListenerThread(NULL), countedAngle(false), disableAudio(false), disableGPS(false), fixedNorth(false), fullZoneCircle(false), garmin(false), groundSpeedInKmh(false), recordNMEA(false), sceneryMode(false), showTracks(false), showingTracks(false), stopped(false), testing(false), useMGRS(false), useDMS(false), useDD(false), useTracker(false), recordVideoImages(false), angleSeconds(0.0), lastTrackAngle(0.0), vesselAngle(0.0), vesselVelocity(0.0), vesselZoneRadius(0.0), trackAngle(0.0), trackTimeRate(0.0), trackToleranceSecs(0.0), videoNumber(0), viewNumber(0), numberVideos(0), usbPacketSize(0L), idVendor(0), idProduct(0), gpsBuffer(NULL), garminSeconds(0.0) {
    memset(&angleTime, 0, sizeof angleTime);
    memset(&gpsTime, 0, sizeof gpsTime);
    struct tm tm;
    memset(&tm, 0, sizeof tm);
    tm.tm_mday = 31;
    tm.tm_mon = 11;
    tm.tm_year = 89;
#ifdef WIN32
    garminTime = mktime(&tm) - _timezone;
#else
    garminTime = mktime(&tm) - timezone;
#endif
}

LiveView::~LiveView() {
    // finish the recordings first: the raise below ends the process
    closeVideoListStreams();
    if (nmeaOutStream != NULL) {
        nmeaOutStream->close();
        nmeaOutStream = NULL;
    }
    int error = 0;
    if (gpsListenerThread != NULL) {
        // wakes up the GPS listener that is blocked in reading the GPS
        raise(SIGINT);
        if (gpsListenerThread->cancel() ||
            gpsListenerThread->join()) {
            error = errno;
        }
    }
    delete[] videoCallbacks;
    delete[] playbackVideos;
    if (error != 0) {
        throw Support::makeMessage("OpenThreads", strerror(error));
    }
}
void LiveView::readProperties()
{
    common::Properties properties;
    properties.load("LiveView.properties");
    for (common::Properties::iterator property = properties.begin();
         property != properties.end(); property++) {
        const string &name = property->first;
        string &value = *property->second;
        if (name == "NMEADirectory") {
            NMEADirectory = Support::toPhysicalPath(value);
        } else if (name == "altitude") {
            gpsVesselCoordinates.z = atof(value.c_str());
        } else if (name == "videoConfig") {
            videoConfig = value;
        } else if (name == "useTracker") {
            useTracker = Support::isTrueOrFalse(value);
        } else if (name == "countedAngle") {
            countedAngle = Support::isTrueOrFalse(value);
        } else if (name == "dataDirectory") {
            dataDirectory = Support::toPhysicalPath(value);
        } else if (name == "databaseDirectory") {
            databaseDirectory = Support::toPhysicalPath(value);
        } else if (name == "disableAudio") {
            disableAudio = Support::isTrueOrFalse(value);
        } else if (name == "disableGPS") {
            disableGPS = Support::isTrueOrFalse(value);
        } else if (name == "fixedNorth") {
            fixedNorth = Support::isTrueOrFalse(value);
        } else if (name == "fontName") {
            fontName = Support::toPhysicalPath(value);
        } else if (name == "fullZoneCircle") {
            fullZoneCircle = Support::isTrueOrFalse(value);
        } else if (name == "garmin") {
            garmin = Support::isTrueOrFalse(value);
        } else if (name == "gpsUsbDeviceGuid") {
            gpsUsbDeviceGuid = value;
        } else if (name == "groundSpeedInKmh") {
            groundSpeedInKmh = Support::isTrueOrFalse(value);
        } else if (name == "idProduct") {
            idProduct = atoi(value.c_str());
        } else if (name == "idVendor") {
            idVendor = atoi(value.c_str());
        } else if (name == "latitude") {
            gpsVesselCoordinates.y = atof(value.c_str());
        } else if (name == "longitude") {
            gpsVesselCoordinates.x = atof(value.c_str());
        } else if (name == "numberVideos") {
            numberVideos = atoi(value.c_str());
        } else if (name == "recordNMEA") {
            recordNMEA = Support::isTrueOrFalse(value);
        } else if (name == "serialPortName") {
            serialPortName = value;
        } else if (name == "sceneryMode") {
            sceneryMode = Support::isTrueOrFalse(value);
        } else if (name == "showTracks") {
            showTracks = Support::isTrueOrFalse(value);
        } else if (name == "socketHost") {
            socketHost = value;
        } else if (name == "socketPort") {
            socketPort = atoi(value.c_str());
        } else if (name == "testing") {
            testing = Support::isTrueOrFalse(value);
        } else if (name == "trackTimeRate") {
            trackTimeRate = atof(value.c_str());
        } else if (name == "trackToleranceSecs") {
            trackToleranceSecs = atof(value.c_str());
        } else if (name == "vesselModel") {
            vesselModel = value;
        } else if (name == "recordVideoImages") {
            recordVideoImages = Support::isTrueOrFalse(value);
        } else {
            throw new string("Unknown property " + name);
        }
    }
}

void LiveView::readNMEA(const string &filePath) {
    cout << "readNMEA " << filePath << endl;
    osgDB::ifstream in(filePath.c_str());
    if (!in.is_open()) {
        throw new string("NMEA file " + filePath + " not found");
    }
    nmea.readInputStream(in, &stopped);
    in.close();
}

void LiveView::extrapolateVesselCoordinates()
{
    if (gpsTime.time == 0L || vesselVelocity == 0) {
        return;
    }
    timeb currentTime;
    ftime(&currentTime);
    double seconds = toSeconds(currentTime, gpsTime);
    //  if (seconds < 1.0 / 24.0) return;
    double distance = vesselVelocity * (seconds / 60.0 / 60.0) * 1000.0;
    /*
      #ifdef DEBUG
      cout << "seconds=" << seconds << endl;
      cout << "distance=" << distance << endl;
      cout << "trackAngle=" << trackAngle << endl;
      #endif
    */
    Coordinates coordinatesRadians;
    GeoMath::destination(DegreesToRadians(gpsVesselCoordinates.y), DegreesToRadians(gpsVesselCoordinates.x),
                         trackAngle, distance, coordinatesRadians.y, coordinatesRadians.x);
    vesselCoordinates.x = RadiansToDegrees(coordinatesRadians.x);
    vesselCoordinates.y = RadiansToDegrees(coordinatesRadians.y);
    /*
      vesselCoordinates.x = gpsVesselCoordinates.x + cos(trackAngle) * distance;
      vesselCoordinates.y = gpsVesselCoordinates.y + sin(trackAngle) * distance;
      // vesselCoordinates.z = gpsVesselCoordinates.z;
      */
}

// Called by the GPS threads and by the update traversal: only the state of
// the vessel is computed here. applyVessel() moves the scene graph and the
// camera in the update traversal.
bool LiveView::relocateVessel(bool extraPolate)
{
    std::lock_guard<std::recursive_mutex> lock(vesselMutex);
    if (lastVesselCoordinates == gpsVesselCoordinates) {
        if (extraPolate) {
            extrapolateVesselCoordinates();
        }
        else {
            return false;
        }
    } else {
        if (gpsTime.time != 0L) {
            for (unsigned int videoIndex = 0; videoIndex < numberVideos; videoIndex++) {
                if (!videoCallbacks[videoIndex]->imageVesselCoordinatesUpdated) {
                    if (videoCallbacks[videoIndex]->imageVesselCoordinates != gpsVesselCoordinates) {
                        videoCallbacks[videoIndex]->imageVesselCoordinates = gpsVesselCoordinates;
                        if (recordVideoImages) {
                            videoCallbacks[videoIndex]->imageVesselCoordinatesUpdated = true;
                        }
                    }
                }
            }
        } else {
            homeViewpointPending = true;
        }
        ftime(&gpsTime);
        lastVesselCoordinates = gpsVesselCoordinates;
        vesselCoordinates = gpsVesselCoordinates;
        setVesselAngle();
        vesselAngleDirty = true;
    }
    vesselDirty = true;
    return true;
}

void LiveView::applyVessel()
{
    std::lock_guard<std::recursive_mutex> lock(vesselMutex);
    if (homeViewpointPending && earthManipulator != NULL) {
        homeViewpointPending = false;
        if (tethered) {
            earthManipulator->setViewpoint(tetherViewpoint(), VP_DURATION);
        } else {
            Viewpoint viewpoint("home", gpsVesselCoordinates.x, gpsVesselCoordinates.y, gpsVesselCoordinates.z, 0.0, -89.0, 1344.1420285);
            earthManipulator->setViewpoint(viewpoint, VP_DURATION);
        }
    }
    if (vesselAngleDirty && vesselAngleTransform.valid()) {
        vesselAngleDirty = false;
        vesselAngleTransform->setMatrix(Matrix::rotate(-vesselAngle, 0.0f, 0.0f, 1.0f));
    }
    if (vesselDirty && vesselTransform.valid() && mapNode.valid()) {
        vesselDirty = false;
        // the vessel coordinates are WGS84 longitude, latitude and altitude
        GeoPoint point(SpatialReference::get("wgs84"),
                       vesselCoordinates.x, vesselCoordinates.y, vesselCoordinates.z,
                       osgEarth::ALTMODE_ABSOLUTE);
        Matrixd matrix;
        point.transform(mapNode->getMapSRS()).createLocalToWorld(matrix);
        vesselTransform->setMatrix(matrix);
    }
}
void LiveView::setVesselAngle()
{
    timeb currentTime;
    ftime(&currentTime);
    if (angleTime.time > 0L && angleSeconds > 0.0) {
        double seconds = toSeconds(currentTime, angleTime),
            factor = seconds / angleSeconds;
        if (factor > 1.0) {
            factor = 1.0;
        }
        vesselAngle = lastTrackAngle + (trackAngle - lastTrackAngle) * factor;
    } else {
        vesselAngle = trackAngle;
    }
    if (angleVesselCoordinates != gpsVesselCoordinates) {
        if (countedAngle) {
            lastTrackAngle = trackAngle;
            //trackAngle = gpsVesselCoordinates.angle(angleVesselCoordinates);
            trackAngle = osgEarth::GeoMath::bearing(DegreesToRadians(angleVesselCoordinates.y),
                                                    DegreesToRadians(angleVesselCoordinates.x),
                                                    DegreesToRadians(gpsVesselCoordinates.y),
                                                    DegreesToRadians(gpsVesselCoordinates.x));
        }
        if (angleTime.time > 0L) {
            angleSeconds = toSeconds(currentTime, angleTime);
        }
        angleTime = currentTime;
        angleVesselCoordinates = gpsVesselCoordinates;
    }
}

void LiveView::writeVideoImage(Video *video, string name, int videoIndex)
{
    stringstream nameStream;
    nameStream << dataDirectory << FILE_SEPARATOR << "video_" << videoIndex << FILE_SEPARATOR << name;
    {
        OpenThreads::ScopedLock<OpenThreads::Mutex> lock(video->getMutex());
        writeImageFile(*video->getStream(), nameStream.str());
    }
    *videoCallbacks[videoIndex]->videoListStream << name << endl;
}
void LiveView::flipVideoImages()
{
    for (unsigned int videoIndex = 0; videoIndex < numberVideos; videoIndex++) {
        stringstream nameStream;
        nameStream << dataDirectory << FILE_SEPARATOR << "video_" << videoIndex;
        flipVideoImages(nameStream.str());
    }
}

void LiveView::flipVideoImages(const string &dirPath)
{
#ifdef WIN32
    struct _finddata_t finddata;
    intptr_t h = _findfirst((char *)(dirPath + "\\*.*").c_str(), &finddata);
    if (h == -1) {
        throw Support::makeMessage(dirPath.c_str(), strerror(errno));
    }
#else
    DIR *dir;
    struct dirent *dirent;
    dir = opendir(dirPath.c_str());
    if (!dir) {
        throw new string("Directory " + dirPath + " not found");
    }
#endif
    for (;;) {
        const char *fileName;
#ifdef WIN32
        fileName = finddata.name;
        if (*fileName == '.') {
            continue;
        }
        string pathName = dirPath + "\\" + fileName;
        if (finddata.attrib & _A_SUBDIR) {
            flipVideoImages(pathName);
            continue;
        }
#else
        dirent = readdir(dir);
        if (!dirent) {
            break;
        }
        fileName = dirent->d_name;
        if (*fileName == '.') {
            continue;
        }
        string pathName = dirPath + "/" + fileName;
        struct stat st;
        if (stat(pathName.c_str(), &st)) {
            throw new string("stat failed");
        }
        if (st.st_mode & S_IFDIR) {
            flipVideoImages(pathName);
            continue;
        }
#endif
        flipVideoImage(pathName);
#ifdef WIN32
        if (_findnext(h, &finddata) != 0) {
            break;
        }
#endif
    }
}

void LiveView::flipVideoImage(const string &filePath) {
    cout << "Flipping video image " << filePath << endl;
    ref_ptr<Image> videoImage = readImageFile(filePath);
    if (!videoImage) {
        return;
    }
    videoImage->flipVertical();
    stringstream nameStream;
    writeImageFile(*videoImage, filePath);
}

void LiveView::setupKeySwitchMatrixManipulator(Viewer &viewer, ArgumentParser &arguments)
{
    // set up the camera manipulators.
    earthManipulator = new EarthManipulator();
    earthManipulator->getSettings()->setArcViewpointTransitions( true );
	/*
      KeySwitchMatrixManipulator *keyswitchManipulator = new KeySwitchMatrixManipulator;
      keyswitchManipulator->addMatrixManipulator(GUIEventAdapter::KEY_F1, "Earth", earthManipulator);
      keyswitchManipulator->addMatrixManipulator(GUIEventAdapter::KEY_F2, "Trackball", new TrackballManipulator());
      keyswitchManipulator->addMatrixManipulator(GUIEventAdapter::KEY_F3, "Flight", new FlightManipulator());
      keyswitchManipulator->addMatrixManipulator(GUIEventAdapter::KEY_F4, "Drive", new DriveManipulator());
      keyswitchManipulator->addMatrixManipulator(GUIEventAdapter::KEY_F5, "Terrain", new TerrainManipulator());
      {
      string pathfile;
      char keyForAnimationPath = '5';
      while (arguments.read("-p", pathfile)) {
      AnimationPathManipulator* apm = new AnimationPathManipulator(pathfile);
      if (apm || !apm->valid()) {
      unsigned int num = keyswitchManipulator->getNumMatrixManipulators();
      keyswitchManipulator->addMatrixManipulator(keyForAnimationPath, "Path", apm);
      keyswitchManipulator->selectMatrixManipulator(num);
      ++keyForAnimationPath;
      }
      }
      }
      keyswitchManipulator->selectMatrixManipulator(0);
      viewer.setCameraManipulator(keyswitchManipulator);
	*/
    viewer.setCameraManipulator(earthManipulator);
}

void LiveView::setupApplicationUsage(ArgumentParser &arguments)
{
    ApplicationUsage *applicationUsage = arguments.getApplicationUsage();
    applicationUsage->setApplicationName(arguments.getApplicationName());
    applicationUsage->setDescription(arguments.getApplicationName() + " is the standard OpenSceneGraph example which loads and visualises 3d models.");
    applicationUsage->setCommandLineUsage(arguments.getApplicationName() + " [options] filename ...");
    applicationUsage->addCommandLineOption("--animateSky", "animates the sun across the sky");
    applicationUsage->addCommandLineOption("--autoclip", "activates the auto clip-plane handler");
    applicationUsage->addCommandLineOption("--image <filename>", "Load an image and render it on a quad");
    applicationUsage->addCommandLineOption("--dem <filename>", "Load an image/DEM and render it on a HeightField");
    applicationUsage->addCommandLineOption("--flipVideoImages", "flips all video images vertically and exits");
    applicationUsage->addCommandLineOption("--kml <kml file>", "Reads in a KML file.");
    applicationUsage->addCommandLineOption("--login <url> <username> <password>", "Provide authentication information for http file access.");
    applicationUsage->addCommandLineOption("--numberVideos <number of cameras>", "Provide number of video cameras.");
    applicationUsage->addCommandLineOption("--sky", "activates the atmospheric model");
    applicationUsage->addCommandLineOption("--tracker", "tracks the ARToolKit pattern in the first video (or useTracker=true in LiveView.properties)");
    applicationUsage->addCommandLineOption("--ocean", "activates the ocean surface model");
    applicationUsage->addCommandLineOption("--dms", "format coordinates as degrees/minutes/seconds");
    applicationUsage->addCommandLineOption("--mgrs", "format coordinates as MGRS");
    applicationUsage->addKeyboardMouseBinding("d", "Change camera to vessel tether mode");
    applicationUsage->addKeyboardMouseBinding("g", "Change video camera view");
    applicationUsage->addKeyboardMouseBinding("i", "Rewind");
    applicationUsage->addKeyboardMouseBinding("n", "Write video snapshot images");
    applicationUsage->addKeyboardMouseBinding("o", "Record/Pause video images");
    applicationUsage->addKeyboardMouseBinding("p", "Play/Pause video images");
    applicationUsage->addKeyboardMouseBinding("q", "Stop play/record video images");
    applicationUsage->addKeyboardMouseBinding("r", "Change view");
    applicationUsage->addKeyboardMouseBinding("u", "Cue");
    applicationUsage->addKeyboardMouseBinding("v", "Dump viewport");
    applicationUsage->addKeyboardMouseBinding("?", "Toggle control panel");
}

void LiveView::setupNMEA()
{
    nmea.nmeaSentences.insert(NMEASENTENCES::value_type(string("GPGGA"), new GGA(*this)));
    nmea.nmeaSentences.insert(NMEASENTENCES::value_type(string("GPRMC"), new RMC(*this)));
    nmea.nmeaSentences.insert(NMEASENTENCES::value_type(string("GPVTG"), new VTG(*this)));
}

Node *LiveView::getVessel()
{
    ref_ptr<osg::Geometry> vesselGeometry = new osg::Geometry();
    ref_ptr<Vec3Array> vesselVertexArray = new Vec3Array(28);
    float x1 = 300.0f, x2 = 200.0f, x3 = 30.0f, y1 = 400.0f, y2 = 300.0f, y3 = 30.0f, z = 30.0f;
    (*vesselVertexArray)[0].set(0.0f, y1, 0.0f);
    (*vesselVertexArray)[1].set(-x1, 0.0f, 0.0f);
    (*vesselVertexArray)[2].set(-x2, 0.0f, -z);
    (*vesselVertexArray)[3].set(0.0f, y2, -z);
    (*vesselVertexArray)[4].set(-x1, 0.0f, 0.0f);
    (*vesselVertexArray)[5].set(-x1, -y1, 0.0f);
    (*vesselVertexArray)[6].set(-x2, -y2, -z);
    (*vesselVertexArray)[7].set(-x2, 0.0f, -z);
    (*vesselVertexArray)[8].set(-x1, -y1, 0.0f);
    (*vesselVertexArray)[9].set(x1, -y1, 0.0f);
    (*vesselVertexArray)[10].set(x2, -y2, -z);
    (*vesselVertexArray)[11].set(-x2, -y2, -z);
    (*vesselVertexArray)[12].set(x1, -y1, 0.0f);
    (*vesselVertexArray)[13].set(x1, 0.0f, 0.0f);
    (*vesselVertexArray)[14].set(x2, 0.0f, -z);
    (*vesselVertexArray)[15].set(x2, -y2, -z);
    (*vesselVertexArray)[16].set(x1, 0.0f, 0.0f);
    (*vesselVertexArray)[17].set(0.0f, y1, 0.0f);
    (*vesselVertexArray)[18].set(0.0f, y2, -z);
    (*vesselVertexArray)[19].set(x2, 0.0f, -z);
    (*vesselVertexArray)[20].set(-x2, y3, -z);
    (*vesselVertexArray)[21].set(x2, y3, -z);
    (*vesselVertexArray)[22].set(-x2, -y3, -z);
    (*vesselVertexArray)[23].set(x2, -y3, -z);
    (*vesselVertexArray)[24].set(-x3, -y2, -z);
    (*vesselVertexArray)[25].set(-x3, y2, -z);
    (*vesselVertexArray)[26].set(x3, -y2, -z);
    (*vesselVertexArray)[27].set(x3, y2, -z);
    normalArray = new Vec3Array(1);
    (*normalArray)[0].set(0.0f, 0.0f, 1.0f);
    vesselGeometry->setVertexArray(vesselVertexArray.get());
    vesselGeometry->setNormalArray(normalArray.get());
    vesselGeometry->setNormalBinding(osg::Geometry::BIND_OVERALL);
    ref_ptr<PrimitiveSet> primitiveSet = new DrawArrays(PrimitiveSet::POLYGON, 0, 4);
    vesselGeometry->addPrimitiveSet(primitiveSet.get());
    primitiveSet = new DrawArrays(PrimitiveSet::POLYGON, 4, 4);
    vesselGeometry->addPrimitiveSet(primitiveSet.get());
    primitiveSet = new DrawArrays(PrimitiveSet::POLYGON, 8, 4);
    vesselGeometry->addPrimitiveSet(primitiveSet.get());
    primitiveSet = new DrawArrays(PrimitiveSet::POLYGON, 12, 4);
    vesselGeometry->addPrimitiveSet(primitiveSet.get());
    primitiveSet = new DrawArrays(PrimitiveSet::POLYGON, 16, 4);
    vesselGeometry->addPrimitiveSet(primitiveSet.get());
    primitiveSet = new DrawArrays(PrimitiveSet::QUAD_STRIP, 20, 4);
    vesselGeometry->addPrimitiveSet(primitiveSet.get());
    primitiveSet = new DrawArrays(PrimitiveSet::QUAD_STRIP, 24, 4);
    vesselGeometry->addPrimitiveSet(primitiveSet.get());
    darkBlue = new Vec4(0.0f, 0.0f, 0.3f, 1.0f);
    ref_ptr<Vec4Array> vesselColors = new Vec4Array(1);
    (*vesselColors)[0] = *darkBlue;
    vesselGeometry->setColorArray(vesselColors.get());
    vesselGeometry->setColorBinding(osg::Geometry::BIND_OVERALL);
    Geode *vessel = new Geode();
    vessel->addDrawable(vesselGeometry.get());
    return vessel;
}

void LiveView::setupVessel()
{
    osg::ref_ptr<osg::Node> vessel;
    if (!vesselModel.empty()) {
        vessel = readNodeFile(dataDirectory + FILE_SEPARATOR + vesselModel);
    } else {
        vessel = getVessel();
    }
    vesselTransform = new MatrixTransform();
    vesselAngleTransform = new MatrixTransform();
    vesselAngleTransform->addChild(vessel.get());
    vesselTransform->addChild(vesselAngleTransform.get());
    ref_ptr<VesselUpdateCallback> vesselUpdateCallback = new VesselUpdateCallback(*this);
    vesselTransform->setUpdateCallback(vesselUpdateCallback.get());
}

//------------------------------------------------------------------------

int LiveView::run(int argc, char **argv)
{
    ArgumentParser arguments(&argc, argv);
    // osgEarth 3 has to be initialized before anything of it is used
    osgEarth::initialize(arguments);
    setupApplicationUsage(arguments);
    unsigned int helpType = arguments.readHelpType();
    if (helpType != 0) {
        arguments.getApplicationUsage()->write(cout, helpType);
        return 1;
    }
    // any option left unread are converted into errors to write out later.
    arguments.reportRemainingOptionsAsUnrecognized();
    // report any errors if they have occurred when parsing the program arguments.
    if (arguments.errors()) {
        arguments.writeErrorMessages(cout);
        return 1;
    }
    if (arguments.argc() <= 1) {
        arguments.getApplicationUsage()->write(cout, ApplicationUsage::COMMAND_LINE_OPTION);
        return 1;
    }
    readProperties();
    setupNMEA();
    DisplaySettings::instance()->setMinimumNumStencilBits( 8 );
    Viewer viewer(arguments);

    useMGRS       = arguments.read("--mgrs");
    useDMS        = arguments.read("--dms");
    useDD         = arguments.read("--dd");
    bool useSky        = arguments.read("--sky");
    bool animateSky = arguments.read("--animateSky");
    if (animateSky) {
        useSky = true;
    }
    bool useOcean      = arguments.read("--ocean");
    bool useCoords     = arguments.read("--coords") || useMGRS || useDMS || useDD;
    if (arguments.read("--tracker")) {
        useTracker = true;
    }
    bool useOrtho      = arguments.read("--ortho");
    bool useAutoClip   = arguments.read("--autoclip");
    bool doVideoImageFlip = arguments.read("--flipVideoImages");
    string kmlFile;
    arguments.read( "--kml", kmlFile );
    string url, username, password;
    if (arguments.read("--login", url, username, password)) {
        if (!osgDB::Registry::instance()->getAuthenticationMap()) {
            osgDB::Registry::instance()->setAuthenticationMap(new AuthenticationMap);
            osgDB::Registry::instance()->getAuthenticationMap()->addAuthenticationDetails(url, new AuthenticationDetails(username, password));
        }
    }
    arguments.read( "--numberVideos", numberVideos );
    if (doVideoImageFlip) {
        recordVideoImages = false;
        flipVideoImages();
        return 0;
    }

    // load the .earth file from the command line.
    ref_ptr<Node> earthNode = readNodeFiles( arguments );
    if (!earthNode.valid()) {
        cout << "Unable to load earth model." << endl;
        arguments.getApplicationUsage()->write(cout, ApplicationUsage::NO_HELP);
        return 1;
    }

    // install our default manipulator:
    setupKeySwitchMatrixManipulator(viewer, arguments);

    ref_ptr<Group> earthGroup = new Group();
    earthGroup->addChild( earthNode );

    mapNode = osgEarth::MapNode::findMapNode( earthNode.get() );
    if ( !mapNode.valid() ) {
        cout << "Loaded scene graph does not contain a MapNode - aborting" << endl;
        return 0L;
    }
    // install a canvas for any UI controls we plan to create:
    ControlCanvas* canvas = ControlCanvas::getOrCreate(&viewer);

    Container* mainContainer = canvas->addControl( new VBox() );
    mainContainer->setBackColor( Color(Color::Black, 0.8) );
    mainContainer->setHorizAlign( Control::ALIGN_LEFT );
    mainContainer->setVertAlign( Control::ALIGN_BOTTOM );

    // look for external data:
    const Config& externals = mapNode->externalConfig();

    const Config& skyConf         = externals.child("sky");
    const Config& oceanConf       = externals.child("ocean");
    const Config& annoConf        = externals.child("annotations");
    const Config& declutterConf   = externals.child("decluttering");
    Config        viewpointsConf  = externals.child("viewpoints");

    // Loading a viewpoint list from the earth file:
    if ( !viewpointsConf.empty() ) {
        // read in viewpoints, if any
        vector<Viewpoint> viewpoints;
        const ConfigSet& children = viewpointsConf.children();
        if ( children.size() > 0 )
            {
                for( ConfigSet::const_iterator i = children.begin(); i != children.end(); ++i ) {
                    viewpoints.push_back( Viewpoint(*i) );
                }
            }
        if ( viewpoints.size() > 0 )
            {
                Control* viewpointControl = ViewpointControlFactory(*this).create(viewpoints, &viewer);
                if ( viewpointControl ) {
                    mainContainer->addControl( viewpointControl );
                }
            }
    }

    // Adding a sky model:
    if ( useSky || !skyConf.empty() ) {
        double hours = skyConf.value( "hours", 12.0 );
        sky = SkyNode::create();
        sky->setDateTime( DateTime(2011, 3, 6, hours) );
        sky->attach( &viewer );
        // the sky has to be the parent of the map to light it
        earthGroup->replaceChild( earthNode.get(), sky.get() );
        sky->addChild( earthNode.get() );
        Control* skyControl = SkyControlFactory(*this).create(sky.get(), &viewer);
        if ( skyControl ) {
            mainContainer->addControl( skyControl );
        }
    }

    // Adding an ocean model:
    if ( useOcean || !oceanConf.empty() ) {
        // the ocean is a layer of the map in osgEarth 3
        ocean = new SimpleOceanLayer( SimpleOceanLayer::Options(oceanConf) );
        if ( ocean.valid() ) {
            mapNode->getMap()->addLayer( ocean.get() );
            Control* oceanControl = OceanControlFactory(*this).create(ocean.get(), &viewer);
            if ( oceanControl ) {
                mainContainer->addControl( oceanControl );
            }
        }
    }

    // Load a KML file if specified
    if ( !kmlFile.empty() ) {
        osgEarth::KML::KMLOptions kmlOptions;
        kmlOptions.declutter() = true;
        Node* kml = osgEarth::KML::load( URI(kmlFile), mapNode.get(), kmlOptions );
        if ( kml )
            {
                Control* annotationGraphControl = AnnotationGraphControlFactory(*this).create(kml, &viewer);
                if ( annotationGraphControl )
                    {
                        annotationGraphControl->setVertAlign( Control::ALIGN_TOP );
                        canvas->addControl( annotationGraphControl);
                    }

                earthGroup->addChild( kml );

            }
    }

    // Annotations in the map node externals:
    if ( !annoConf.empty() ) {
        Group* annotations = 0L;
        AnnotationRegistry::instance()->create( mapNode.get(), annoConf, NULL, annotations );
        if ( annotations )
            {
                earthGroup->addChild( annotations );
            }
    }

    // Configure the de-cluttering engine for labels and annotations:
    if ( !declutterConf.empty() ) {
        osgEarth::ScreenSpaceLayout::setOptions( osgEarth::ScreenSpaceLayoutOptions(declutterConf) );
    }
    
    // Configure the mouse coordinate readout:
    if ( useCoords ) { 
        Control* mouseCoords = MouseCoordsControlFactory(*this).create(mapNode.get(), &viewer);
        canvas->addControl(mouseCoords);
    }

    // Configure for an ortho camera:
    if ( useOrtho ) {
        // osgEarth 3 has no orthographic mode in the EarthManipulator any more
        cout << "--ortho is not supported by osgEarth 3 and is ignored" << endl;
    }

    if (useAutoClip ) {
        viewer.getCamera()->addCullCallback( new AutoClipPlaneCullCallback(mapNode.get()) );
    }

    earthGroup->addChild( canvas );
    // osgEarth benefits from pre-compilation of GL objects in the pager. In newer versions of
    // OSG, this activates OSG's IncrementalCompileOpeartion in order to avoid frame breaks.
    viewer.getDatabasePager()->setDoPreCompile( true );
    setupVessel();

    earthGroup->addChild(vesselTransform.get());

    modelSwitch = new Switch();
    modelSwitch->addChild(earthGroup.get());

    videoModelSwitch = new Switch();
    playbackVideoModelSwitch = new Switch();

    vector<string> videoDevices = USBFinder::findUSBDevices("Image");
    if (!videoConfig.empty()) {
        // an explicit videoConfig also works without a device that can be found
        // (image files, network streams, ...): at least one camera is used
        while (videoDevices.size() < (numberVideos == 0 ? 1 : numberVideos)) {
            videoDevices.push_back("");
        }
    }
    numberVideos = numberVideos == 0 ? videoDevices.size() : (unsigned int)min((size_t)numberVideos, videoDevices.size());
    setupVideo();

    ref_ptr<Group> sceneGroup = new Group();
    for (unsigned int videoIndex = 0; videoIndex < numberVideos; videoIndex++) {
        if (addVideo(sceneGroup.get(), videoDevices[videoIndex], videoIndex) != 0) {
            cout << "failed opening video " << videoIndex << endl;
            return 0;
        }
    }
    Container* controlContainer = canvas->addControl( new VBox() );

    controlContainer->setBackColor( Color(Color::Black, 0.8) );
    controlContainer->setHorizAlign( Control::ALIGN_RIGHT );
    controlContainer->setVertAlign( Control::ALIGN_BOTTOM );

    Action actions[] = {action_change_tether_mode, action_change_view, action_change_video_view, action_write_video_snapshots, action_record_pause, action_play_pause, action_stop, action_cue, action_rewind};
    Control *actionControl = ActionControlFactory(*this).create(actions, sizeof actions / sizeof(Action), &viewer);
    controlContainer->addControl(actionControl);

    videoModelSwitch->addChild(canvas);
    playbackVideoModelSwitch->addChild(canvas);

    videoModelSwitch->setSingleChildOn(0);
    modelSwitch->addChild(videoModelSwitch.get());
    playbackVideoModelSwitch->setSingleChildOn(0);
    modelSwitch->addChild(playbackVideoModelSwitch.get());
    modelSwitch->setSingleChildOn(0);
    sceneGroup->addChild(modelSwitch.get());

    viewer.setSceneData(sceneGroup);

    viewer.addEventHandler(new LiveViewEventHandler(*this));

    // add some stock OSG handlers:
    viewer.addEventHandler(new HelpHandler(arguments.getApplicationUsage()));
    viewer.addEventHandler(new RecordCameraPathHandler);
    viewer.addEventHandler(new ScreenCaptureHandler);
    viewer.addEventHandler(new StatsHandler());
    viewer.addEventHandler(new WindowSizeHandler());
    viewer.addEventHandler(new ThreadingHandler());
    viewer.addEventHandler(new LODScaleHandler());
    viewer.addEventHandler(new StateSetManipulator(viewer.getCamera()->getOrCreateStateSet()));

    relocateVessel(false);
    applyVessel();
    if (recordNMEA) {
        nmeaOutStream = new osgDB::ofstream((dataDirectory + FILE_SEPARATOR + "nmea.txt").c_str());
    }
    if (!disableGPS) {
        tethered = true;
        earthManipulator->setViewpoint(tetherViewpoint());
        if (!serialPortName.empty()) {
            cout << "Reading GPS from serial port" << endl;
            SerialBuffer *serialBuffer = new SerialBuffer(serialPortName);
            serialBuffer->setSerialPortParameters(4800, 8, SerialBuffer::StopBits1, SerialBuffer::ParityNone, SerialBuffer::FlowControlNone);
            gpsBuffer = serialBuffer;
        } else if (idVendor || !gpsUsbDeviceGuid.empty()) {
#ifdef USE_WIN_USB
            cout << "Reading GPS from USB GUID=" << gpsUsbDeviceGuid << endl;
            gpsBuffer = new USBBuffer(gpsUsbDeviceGuid, true, false, false, true);
#else
            cout << "Reading GPS from USB idVendor=" << idVendor << ", idProduct=" << idProduct << endl;
            gpsBuffer = new USBBuffer(idVendor, idProduct, true, false, false);
#endif
        } else {
            cout << "Reading GPS from socket" << endl;
            gpsBuffer = new SocketBuffer(socketHost, socketPort);
        }
        cout << "Starting GPS listener thread" << endl;
        gpsListenerThread = new GpsListenerThread(*this);
        int rv = gpsListenerThread->start();
        if (rv) {
            throw Support::makeMessage("OpenThreads", strerror(rv == -1 ? errno : rv));
        }
        cout << "GPS listener thread started" << endl;
    }
    openVideoListStreams();
    viewer.realize();
    return viewer.run();
}

int main(int argc, char **argv)
{
    int returnValue = 0;
    LiveView *liveView = NULL;
    osgEarth::setNotifyLevel(osg::ALWAYS);
    try {
        liveView = new LiveView();
        returnValue = liveView->run(argc, argv);
    } catch (string *message) {
        cout << *message << endl;
        delete message;
    }
    if (liveView) {
        delete liveView;
    }
    return returnValue;
}

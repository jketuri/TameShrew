#ifndef _js_PlaybackVideo_hpp_
#define _js_PlaybackVideo_hpp_

#include <osg/Object>
#include <osg/ImageStream>
#include <osg/Notify>
#include <osg/Timer>
#include <osgDB/FileUtils>
#include <osgDB/ReadFile>
#include <osgDB/fstream>
#include <iostream>
#include <iomanip>
#include <string>

#include <osgART/PluginManager>
#include <osgART/Video>
#include <osgART/VideoConfiguration>
#include <osgART/VideoStream>

#include "Datum.hpp"
#include "common.hpp"

/**
 * Plays back the images LiveView has recorded in a "video_<n>" directory.
 * The directory has a "video_<n>.txt" list next to it whose lines are the
 * image file names (which carry the time and the coordinates of the image).
 *
 * It is an osgART::Video: the frames are delivered through its VideoStream
 * (see getStream()).  The directory is given in
 * getOrCreateConfiguration()->config.
 */
class PlaybackVideo : public osgART::Video
{
public:
    PlaybackVideo();

    PlaybackVideo(const PlaybackVideo &,
                  const osg::CopyOp& copyop = osg::CopyOp::SHALLOW_COPY);

    virtual ~PlaybackVideo();

    META_Object(osgART, PlaybackVideo)

    PlaybackVideo& operator = (const PlaybackVideo &);

    /** Size of the stream when no images are recorded yet. */
    void setDefaultSize(int width, int height) { defaultWidth = width; defaultHeight = height; }

    /** Reads the first image and allocates the stream. */
    virtual bool init();
    virtual bool close(bool waitForThread = true);
    virtual bool start() { return true; }
    virtual bool stop() { return true; }
    /** Delivers the next recorded image when it is due. */
    virtual bool update(osg::NodeVisitor* nv = 0L);

    void seek(double time);
    void play();
    void pause();
    void rewind();

    /** Status of the playback (the status of the video stream). */
    osg::ImageStream::StreamStatus getPlaybackStatus();

    /** Called for each image shown; LiveView moves the vessel here. */
    virtual bool relocateVessel(const Coordinates &coordinates);

private:
    osgDB::ifstream *videoListStream;
    Coordinates videoImageCoordinates;
    time_t startTimer;
    time_t videoImageTimer;
    time_t videoImageStartTimer;
    osg::ref_ptr<osg::Image> videoImage[2];
    int videoImageIndex;
    int defaultWidth;
    int defaultHeight;
    bool readVideoImageData(std::string &name);
    osg::Image *readVideoImage();
    bool clear();
    void closeVideoList();
    osgART::VideoStream *stream();
};

#endif

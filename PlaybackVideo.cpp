#include "PlaybackVideo.hpp"

#include <string.h>
#include <time.h>

using namespace std;

PlaybackVideo::PlaybackVideo() : osgART::Video(),
                                 videoListStream(NULL),
                                 startTimer((time_t)0),
                                 videoImageTimer((time_t)0),
                                 videoImageStartTimer((time_t)0),
                                 videoImageIndex(0),
                                 defaultWidth(640),
                                 defaultHeight(480)
{
    memset(&videoImageCoordinates, 0, sizeof videoImageCoordinates);
}

PlaybackVideo::PlaybackVideo(const PlaybackVideo &,
                             const osg::CopyOp&/* = CopyOp::SHALLOW_COPY*/) : osgART::Video(),
                                                                          videoListStream(NULL),
                                                                          startTimer((time_t)0),
                                                                          videoImageTimer((time_t)0),
                                                                          videoImageStartTimer((time_t)0),
                                                                          videoImageIndex(0),
                                 defaultWidth(640),
                                 defaultHeight(480)
{
    memset(&videoImageCoordinates, 0, sizeof videoImageCoordinates);
}

PlaybackVideo::~PlaybackVideo()
{
    this->close(false);
}

PlaybackVideo&
PlaybackVideo::operator=(const PlaybackVideo &)
{
    return *this;
}

osgART::VideoStream *
PlaybackVideo::stream()
{
    return _videoStreamList.empty() ? NULL : _videoStreamList[0].get();
}

bool
PlaybackVideo::init()
{
    if (!clear()) {
        // nothing recorded yet: a black image of the default size
        _videoStreamList.clear();
        osg::ref_ptr<osgART::VideoStream> videoStream = new osgART::VideoStream();
        videoStream->allocateImage(defaultWidth, defaultHeight, 1, GL_RGB, GL_UNSIGNED_BYTE, 1);
        memset(videoStream->data(), 0, videoStream->getTotalSizeInBytes());
        videoStream->setDataVariance(osg::Object::DYNAMIC);
        _videoStreamList.push_back(videoStream);
        return false;
    }
    // report the actual image size
    osg::notify(osg::INFO) << std::dec << "PlaybackVideo::init() size of video " <<
        videoImage[0]->s() << " x " << videoImage[0]->t() << std::endl;
    // create a stream of the same size (packing set to 1)
    _videoStreamList.clear();
    osg::ref_ptr<osgART::VideoStream> videoStream = new osgART::VideoStream();
    videoStream->allocateImage(videoImage[0]->s(), videoImage[0]->t(), videoImage[0]->r(),
                               videoImage[0]->getPixelFormat(), videoImage[0]->getDataType(), 1);
    videoStream->setDataVariance(osg::Object::DYNAMIC);
    _videoStreamList.push_back(videoStream);
    return true;
}

void
PlaybackVideo::closeVideoList()
{
    if (videoListStream != NULL) {
        videoListStream->close();
        delete videoListStream;
        videoListStream = NULL;
    }
}

bool
PlaybackVideo::close(bool/* waitForThread*/)
{
    closeVideoList();
    return true;
}

void
PlaybackVideo::seek(double time)
{
    close(false);
    if (!clear()) {
        return;
    }
    while (videoImageTimer - videoImageStartTimer < time) {
        string name;
        if (!readVideoImageData(name)) {
            return;
        }
    }
    if (stream() != NULL) {
        stream()->seek(time);
    }
}

void
PlaybackVideo::play()
{
    if (stream() == NULL) {
        return;
    }
    if (stream()->getStatus() != osg::ImageStream::PAUSED) {
        close(false);
        if (!clear()) {
            return;
        }
    }
    if (videoImage[videoImageIndex].valid()) {
        videoImageStartTimer = videoImageTimer;
        time(&startTimer);
    }
    stream()->play();
}

void
PlaybackVideo::pause()
{
    if (stream() != NULL) {
        stream()->pause();
    }
}

void
PlaybackVideo::rewind()
{
    pause();
    seek(0);
    if (stream() != NULL) {
        stream()->rewind();
    }
}

osg::ImageStream::StreamStatus
PlaybackVideo::getPlaybackStatus()
{
    return stream() != NULL ? stream()->getStatus() : osg::ImageStream::INVALID;
}

bool
PlaybackVideo::update(osg::NodeVisitor* nv)
{
    if (stream() != NULL && stream()->getStatus() == osg::ImageStream::PLAYING &&
        videoImage[videoImageIndex].valid()) {
        time_t timer;
        time(&timer);
        if (timer - startTimer >= videoImageTimer - videoImageStartTimer) {
            OpenThreads::ScopedLock<OpenThreads::Mutex> _lock(this->getMutex());
            osg::Timer t;
            osg::Image *image = videoImage[videoImageIndex].get();
            // the stream shows the image data without copying it
            stream()->setImage(image->s(), image->t(), image->r(),
                               image->getInternalTextureFormat(),
                               image->getPixelFormat(),
                               image->getDataType(),
                               image->data(), osg::Image::NO_DELETE, 1);
            // hopefully report some interesting data
            if (nv) {
                const osg::FrameStamp *framestamp = nv->getFrameStamp();
                if (framestamp && _stats.valid()) {
                    _stats->setAttribute(framestamp->getFrameNumber(),
                                         "Capture time taken", t.time_m());
                }
            }
            relocateVessel(videoImageCoordinates);
            videoImageIndex = videoImageIndex == 0 ? 1 : 0;
            videoImage[videoImageIndex] = readVideoImage();
            if (!videoImage[videoImageIndex].valid()) {
                rewind();
            }
        }
        return true;
    }
    return false;
}

bool
PlaybackVideo::relocateVessel(const Coordinates &/*coordinates*/)
{
    return false;
}

bool
PlaybackVideo::readVideoImageData(string &name)
{
    if (videoListStream == NULL || videoListStream->eof()
        || !getline(*videoListStream, name)) {
        return false;
    }
    struct tm videoImageTime;
    memset(&videoImageTime, 0, sizeof videoImageTime);
    memset(&videoImageCoordinates, 0, sizeof videoImageCoordinates);
    string::size_type offset = 0, index = name.find_first_of('-');
    videoImageTime.tm_year = atoi(name.substr(offset, index).c_str()) - 1900;
    offset = index + 1;
    index = name.find_first_of('-', offset);
    videoImageTime.tm_mon = atoi(name.substr(offset, index).c_str()) - 1;
    offset = index + 1;
    index = name.find_first_of('_', offset);
    videoImageTime.tm_mday = atoi(name.substr(offset, index).c_str());
    offset = index + 1;
    index = name.find_first_of('_', offset);
    videoImageTime.tm_hour = atoi(name.substr(offset, index).c_str());
    offset = index + 1;
    index = name.find_first_of('_', offset);
    videoImageTime.tm_min = atoi(name.substr(offset, index).c_str());
    offset = index + 1;
    index = name.find_first_of('_', offset);
    videoImageTime.tm_sec = atoi(name.substr(offset, index).c_str());
    offset = index + 5;
    index = name.find_first_of('_', offset);
    videoImageCoordinates.y = atof(name.substr(offset, index).c_str());
    offset = index + 5;
    index = name.find_first_of('.', offset);
    videoImageCoordinates.x = atof(name.substr(offset, index).c_str());
    videoImageTimer = mktime(&videoImageTime);
    return true;
}

osg::Image *
PlaybackVideo::readVideoImage()
{
    string name;
    if (!readVideoImageData(name)) {
        return NULL;
    }
    stringstream nameStream;
    nameStream << getOrCreateConfiguration()->config << FILE_SEPARATOR << name;
    name = nameStream.str();
    return osgDB::readImageFile(name);
}

bool
PlaybackVideo::clear()
{
    closeVideoList();
    string videoListFilename = getOrCreateConfiguration()->config;
    videoListFilename.append(".txt");
    videoListStream = new osgDB::ifstream(videoListFilename.c_str(), ios::app);
    videoImageIndex = 0;
    // check if the video was successfully opened
    if (!videoListStream->is_open()) {
        closeVideoList();
        return false;
    }
    videoImage[0] = readVideoImage();
    if (!videoImage[0].valid()) {
        return false;
    }
    return true;
}

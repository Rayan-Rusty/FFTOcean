#ifndef FFTOCEAN_BASESCENE_H
#define FFTOCEAN_BASESCENE_H


class BaseScene {
public:

    BaseScene() = default;
    virtual ~BaseScene() = default;


    virtual void Run(float dt) = 0;
    virtual void Initialize() = 0;
    virtual void Update(float dt) = 0;
    virtual void Draw() const = 0;
};


#endif //FFTOCEAN_BASESCENE_H
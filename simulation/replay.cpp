#include <iostream>
#include "../firmware/head_demo/head_demo.ino"

int main() {
    setup();
    loop();
    assert(!attached);
    Serial.key = 'g';
    loop();
    for (int i=0;i<7;++i) assert(pulse[i]==centre[i]);
    std::cout << "ms,D4,D5,D6,D7,D8,D9,D10\n";
    bool closed=false, left=false, right=false, tilted=false;
    for (int t=0;t<=18000;t+=5) {
        auto before = pulse;
        clock_ms = t;
        loop();
        for (int i=0;i<7;++i) {
            assert(pulse[i]>=lowUs[i] && pulse[i]<=highUs[i]);
            assert(std::abs(pulse[i]-before[i])<=22);
        }
        assert(pulse[4]-centre[4]==pulse[6]-centre[6]);
        assert(pulse[3]+pulse[5]==3000);
        closed |= pulse[3]==1280;
        left |= pulse[0]<1100;
        right |= pulse[0]>1300;
        tilted |= pulse[1]!=pulse[2];
        if (USE_QUINTIC && t%1500==1100)
            assert(pulse[0]==centre[0]+poses[(t/1500+1)%poseCount][0]);
        std::cout << t;
        for (int us : pulse) std::cout << ',' << us;
        std::cout << '\n';
    }
    assert(closed && left && right && tilted);
    Serial.key='s';
    auto held=pulse;
    clock_ms+=500;
    loop();
    assert(held==pulse && !running);
    Serial.key='g';
    loop();
    assert(held==pulse && running);
    auto send = [](char key) { Serial.key=key; loop(); };
    auto advance = [](int ms) {
        for(int i=0;i<ms;i+=5) {
            auto prior=pulse;
            clock_ms+=5;
            loop();
            for(int k=0;k<7;++k) {
                assert(pulse[k]>=lowUs[k] && pulse[k]<=highUs[k]);
                assert(std::abs(pulse[k]-prior[k])<=22);
            }
        }
    };
    send('j');
    assert(manualMode && held==pulse);
    adc={1023,1023,0,0};
    advance(1500);
    assert(pulse[0]==1340 && pulse[1]==1795 && pulse[2]==1665);
    assert(pulse[4]==1420 && pulse[6]==1320);
    adc={0,0,1023,1023};
    advance(1500);
    assert(pulse[0]==1060 && pulse[1]==1505 && pulse[2]==1635);
    assert(pulse[4]==1680 && pulse[6]==1580);
    adc={480,544,500,518};
    advance(1500);
    for(int k=0;k<7;++k) assert(pulse[k]==centre[k]);
    adc.fill(1023);
    advance(350);
    send('s');
    held=pulse;
    send('c');
    advance(1000);
    assert(held==pulse && !running && !manualMode);
    send('g');
    advance(600);
    assert(phase==0 && pulse[0]==centre[0]);
    advance(700);
    assert(pulse[0]<centre[0]);
    send('j');
    advance(50);
    send('c');
    advance(100);
    send('j');
    advance(1500);
    assert(manualMode && pulse[0]==1340);
    outputPulse(1,500);
    assert(pulse[1]==highUs[1]);
    outputPulse(2,-500);
    assert(pulse[2]==lowUs[2]);
}

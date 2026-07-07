#include <uhd/usrp/multi_usrp.hpp>
#include <iostream>
#include <string>
#include <complex>
#include <vector>
#include <cmath>
#include <algorithm>

int main(int argc, char* argv[]) {

    if (argc != 5) {
        std::cerr << "Usage: " << argv[0] << " <serial1> <serial2> <frequency> <antenna_spacing>" << std::endl;
        return 1;
    }

    std::string serial1 = argv[1];
    std::string serial2 = argv[2];
    double frequency = std::stod(argv[3]);
    double antenna_spacing = std::stod(argv[4]);

    uhd::usrp::multi_usrp::sptr usrp1 = uhd::usrp::multi_usrp::make("serial=" + serial1);
    uhd::usrp::multi_usrp::sptr usrp2 = uhd::usrp::multi_usrp::make("serial=" + serial2);

    usrp1->set_clock_source("external"); //SET AS EXTERNAL WHEN SPLITTER ARRIVES SO I CAN USE EXTERNAL SIGNAL GEN
    usrp2->set_clock_source("external");
    
    uhd::stream_args_t stream_args("fc32"); // complex float32
    uhd::rx_streamer::sptr rx_stream1 = usrp1->get_rx_stream(stream_args);
    uhd::rx_streamer::sptr rx_stream2 = usrp2->get_rx_stream(stream_args);

    std::vector<std::complex<float>> buffer1(1024);
    std::vector<std::complex<float>> buffer2(1024);
    

    usrp1->set_rx_rate(1e6);
    usrp1->set_rx_gain(30);
    usrp1->set_rx_antenna("RX2");
    uhd::tune_request_t tune_request(frequency);
    usrp1->set_rx_freq(tune_request);

    usrp2->set_rx_rate(1e6);
    usrp2->set_rx_gain(30);
    usrp2->set_rx_antenna("RX2");
    usrp2->set_rx_freq(tune_request);

    usrp1->set_time_now(uhd::time_spec_t(0.0));
    usrp2->set_time_now(uhd::time_spec_t(0.0));

    uhd::stream_cmd_t stream_cmd(uhd::stream_cmd_t::STREAM_MODE_START_CONTINUOUS);
    stream_cmd.stream_now = true;
    rx_stream1->issue_stream_cmd(stream_cmd);
    rx_stream2->issue_stream_cmd(stream_cmd);

    uhd::rx_metadata_t md1, md2;
    size_t num_recieved = rx_stream1->recv(&buffer1.front(), buffer1.size(), md1, 3.0);
    size_t num_recieved2 = rx_stream2->recv(&buffer2.front(), buffer2.size(), md2, 3.0);

    float phase_sum = 0.0;

    for (size_t i = 0; i < std::min(num_recieved, num_recieved2); ++i) {
        std::complex<float> product = buffer1[i] * std::conj(buffer2[i]);
        float phase_difference = std::arg(product);
        phase_sum += phase_difference;
    }

    float phase_average = phase_sum / std::min(num_recieved, num_recieved2);

    double wavelength = 299792458.0 / frequency; // Speed of light / frequency
    double theta = std::asin((phase_average * wavelength) / (2 * M_PI * antenna_spacing));
    std::cout << "Estimated Angle of Arrival: " << theta * (180.0 / M_PI) << " degrees" << std::endl;

 return 0;   
}
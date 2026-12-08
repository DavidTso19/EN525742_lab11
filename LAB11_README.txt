Student: David Tso
Lab 11 general notes on using the software webpage.
I think the software should be relatively self-explanatory, however here are general steps:

1. Unzip the project file using "tar -xvf myproj.tgz" which will result in a folder named "web"
   to be created with contents.
2. Navigate into "web" and run "sudo httpd -p 8080 ." to start webserver.
3. Using any internet browser, navigate to URL "your_zybo_ip:8080".
4. To initialize the PL/Radio, enter the IP address of your PC and click the corresponding button.
5. To test the radio tuning, enter the desired frequencies in the two input boxes for ADC and Radio Tune Center.
   Optionally enable UDP streaming by clicking the checkbox. Finally hit submit to start the radio.
6. To test the Lab 10, click on the corresponding link.
7. To test the Milestone 1, enter the desired IP and number of packets, then hit "Run UDP Sender".
8. If you need to navigate back to the mainpage at any point, just click the back-arrow on your browser
   or navigate to the mainpage URL again.

When verifying using the MATLAB script, note that the plotting frequency was reduced from the original script
provided by the Professor. This is to help reduce the number of dropped packets in MATLAB output since it seems
that MATLAB struggles to process the large number of packets coming in.